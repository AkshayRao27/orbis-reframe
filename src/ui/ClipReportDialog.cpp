#include "ClipReportDialog.h"

#include "../camera/ClipReport.h"

#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace {

using ojson = nlohmann::ordered_json;

// The report's sections by the names the dialog gives them; the others
// (the format, the privacy text) are shown above the tree or not at all.
QString sectionTitle(const std::string &key)
{
    if (key == "app")
        return QObject::tr("This computer and the app");
    if (key == "files")
        return QObject::tr("Files of the recording");
    if (key == "container")
        return QObject::tr("File structure");
    if (key == "maker_metadata")
        return QObject::tr("The camera's own metadata");
    if (key == "reading")
        return QObject::tr("What orbis-reframe made of it");
    if (key == "telemetry")
        return QObject::tr("Motion and GPS (statistics only)");
    if (key == "split_take")
        return QObject::tr("Split recording: how the parts compare");
    if (key == "measurements")
        return QObject::tr("Measurements");
    if (key == "frames")
        return QObject::tr("Pictures");
    return {};
}

QString label(const std::string &key)
{
    QString s = QString::fromStdString(key);
    s.replace(QLatin1Char('_'), QLatin1Char(' '));
    return s;
}

QString valueText(const ojson &v)
{
    if (v.is_string())
        return QString::fromStdString(v.get<std::string>());
    if (v.is_boolean())
        return v.get<bool>() ? QObject::tr("yes") : QObject::tr("no");
    if (v.is_null())
        return QStringLiteral("—");
    if (v.is_number_float())
        return QString::number(v.get<double>(), 'g', 10);
    return QString::fromStdString(v.dump());
}

// An array element's label: what it is called inside, if anything.
QString elementLabel(const ojson &v, size_t i)
{
    if (v.is_object())
        for (const char *k : {"file", "name", "type", "tag", "field", "id", "lens", "list"})
            if (auto it = v.find(k); it != v.end() && !it->is_object() && !it->is_array())
                return QStringLiteral("%1 %2").arg(QString::fromLatin1(k), valueText(*it));
    return QString::number(i + 1);
}

void addChildren(QTreeWidgetItem *parent, const ojson &v)
{
    if (v.is_object()) {
        for (auto it = v.begin(); it != v.end(); ++it) {
            auto *item = new QTreeWidgetItem(parent, {label(it.key())});
            if (it->is_object() || it->is_array())
                addChildren(item, *it);
            else
                item->setText(1, valueText(*it));
        }
    } else if (v.is_array()) {
        for (size_t i = 0; i < v.size(); ++i) {
            const ojson &e = v[i];
            auto *item = new QTreeWidgetItem(parent, {elementLabel(e, i)});
            if (e.is_object() || e.is_array())
                addChildren(item, e);
            else
                item->setText(1, valueText(e));
        }
    }
}

// The report being made off the GUI thread, and what came of it; shared so
// the thread can finish after the dialog has gone.
struct Job {
    std::atomic<bool> stop{false};
    std::atomic<int> permille{0};
    camera::ClipReport report;
};

} // namespace

void showClipReportDialog(QWidget *parent, const QStringList &paths, const QString &diagnostics)
{
    if (paths.isEmpty())
        return;
    QDialog dlg(parent);
    dlg.setObjectName(QStringLiteral("clipReportDialog"));
    dlg.setWindowTitle(QObject::tr("Clip report"));
    dlg.resize(760, 640);
    auto *layout = new QVBoxLayout(&dlg);

    auto *intro = new QLabel(&dlg);
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::RichText);
    QString privacy;
    for (const char *const *p = camera::kClipReportPrivacy; *p; ++p)
        privacy += QStringLiteral("<li>%1</li>").arg(QString::fromUtf8(*p).toHtmlEscaped());
    intro->setText(
        QObject::tr("<p>A clip report describes <b>%1</b> without its pictures: its files, how "
                    "they are built, the camera's metadata and what orbis-reframe makes of it. "
                    "Attach it to an issue instead of sending the clip. Nothing is sent from "
                    "here: you save the file and decide where it goes.</p><ul>%2</ul>")
            .arg(QFileInfo(paths.first()).fileName().toHtmlEscaped(), privacy));
    layout->addWidget(intro);

    auto *progress = new QProgressBar(&dlg);
    progress->setRange(0, 0);
    progress->setFormat(QObject::tr("Reading the clip…"));
    progress->setTextVisible(true);
    layout->addWidget(progress);

    auto *tree = new QTreeWidget(&dlg);
    tree->setObjectName(QStringLiteral("clipReportTree"));
    tree->setColumnCount(2);
    tree->setHeaderLabels({QObject::tr("Section"), QObject::tr("Value")});
    tree->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    tree->header()->resizeSection(0, 300);
    tree->setUniformRowHeights(true);
    tree->hide();
    layout->addWidget(tree, 1);

    auto *status = new QLabel(&dlg);
    status->setObjectName(QStringLiteral("clipReportStatus"));
    status->setWordWrap(true);
    status->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
    status->setOpenExternalLinks(true);
    layout->addWidget(status);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    QPushButton *save = buttons->addButton(QObject::tr("&Save…"), QDialogButtonBox::AcceptRole);
    save->setObjectName(QStringLiteral("clipReportSave"));
    QPushButton *copy = buttons->addButton(QObject::tr("&Copy"), QDialogButtonBox::ActionRole);
    copy->setObjectName(QStringLiteral("clipReportCopy"));
    save->setEnabled(false);
    copy->setEnabled(false);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    auto job = std::make_shared<Job>();
    std::vector<std::string> files;
    for (const QString &p : paths)
        files.push_back(p.toStdString());
    std::vector<std::string> diag;
    for (const QString &line : diagnostics.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
        diag.push_back(line.toStdString());

    QThread *thread = QThread::create([job, files, diag] {
        job->report = camera::MakeClipReport(files, diag, [job](double f) {
            job->permille = static_cast<int>(f * 1000.0);
            return !job->stop.load();
        });
    });
    QPointer<QDialog> guard(&dlg);
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    QObject::connect(thread, &QThread::finished, &dlg, [&, job] {
        if (!guard)
            return;
        progress->hide();
        const ojson &j = job->report.json;
        for (auto it = j.begin(); it != j.end(); ++it) {
            const QString title = sectionTitle(it.key());
            if (title.isEmpty())
                continue;
            auto *top = new QTreeWidgetItem(tree, {title});
            QFont f = top->font(0);
            f.setBold(true);
            top->setFont(0, f);
            addChildren(top, *it);
            top->setExpanded(it.key() == "reading" || it.key() == "files");
        }
        tree->show();
        const qint64 kb = (static_cast<qint64>(job->report.text().size()) + 1023) / 1024;
        status->setText(QObject::tr("%1 KB, as JSON.").arg(kb));
        save->setEnabled(true);
        copy->setEnabled(true);
    });
    // The read's progress: the motion data of a long recording takes a while.
    auto *poll = new QTimer(&dlg);
    QObject::connect(poll, &QTimer::timeout, &dlg, [job, progress] {
        if (const int p = job->permille.load(); p > 0) {
            progress->setRange(0, 1000);
            progress->setValue(p);
        }
    });
    poll->start(200);

    QObject::connect(copy, &QPushButton::clicked, &dlg, [job] {
        QApplication::clipboard()->setText(QString::fromStdString(job->report.text()));
    });
    QObject::connect(save, &QPushButton::clicked, &dlg, [&, job] {
        const QString name = QFileInfo(paths.first()).completeBaseName() +
                             QStringLiteral("-clip-report.json");
        QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (dir.isEmpty() || !QDir(dir).exists())
            dir = QDir::homePath();
        const QString path = QFileDialog::getSaveFileName(
            &dlg, QObject::tr("Save clip report"), QDir(dir).filePath(name),
            QObject::tr("Clip report (*.json)"));
        if (path.isEmpty())
            return;
        QSaveFile out(path);
        const std::string text = job->report.text();
        if (!out.open(QIODevice::WriteOnly) ||
            out.write(text.data(), static_cast<qint64>(text.size())) != static_cast<qint64>(text.size()) ||
            !out.commit()) {
            status->setText(QObject::tr("Couldn't save %1: %2").arg(path, out.errorString()));
            return;
        }
        status->setText(
            QObject::tr("Saved to %1. Attach it to an "
                        "<a href=\"https://github.com/Schabo/orbis-reframe/issues\">issue</a>.")
                .arg(path.toHtmlEscaped()));
    });

    thread->start();
    dlg.exec();
    // Closed while still reading: ask the read to stop; the thread finishes
    // on its own and deletes itself.
    job->stop = true;
}
