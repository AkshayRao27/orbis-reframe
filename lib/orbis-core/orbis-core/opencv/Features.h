// SPDX-License-Identifier: MIT OR Apache-2.0
#pragma once

// OpenCV's feature-point detection (goodFeaturesToTrack), from the header of
// the module that has it in the OpenCV being built against: `features` from
// OpenCV 5 on, imgproc before. CMakeLists.txt links the module by the same
// version test (ORBIS_OPENCV_FEATURES); the two change together. Not through
// OpenCV 5's features2d.hpp, which is only a compatibility header for code
// written for 4. Once the oldest OpenCV supported is 5, files include
// <opencv2/features.hpp> directly and this header goes.

#include <opencv2/core/version.hpp>

#if CV_VERSION_MAJOR >= 5
#include <opencv2/features.hpp>
#else
#include <opencv2/imgproc.hpp>
#endif
