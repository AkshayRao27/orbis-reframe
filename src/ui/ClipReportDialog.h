#pragma once

#include <QString>
#include <QStringList>

class QWidget;

// File > Clip report… and a clip's Save clip report…: a clip report
// (camera::ClipReport) on `paths`, made on a thread, shown as sections the
// owner can look through, then saved as a .json file to attach to an issue,
// or copied. Says at its top what the report holds and leaves out. Nothing
// is sent anywhere. `diagnostics`: Help > About's block, for the report's
// header. Modal; returns when it closes.
void showClipReportDialog(QWidget *parent, const QStringList &paths, const QString &diagnostics);
