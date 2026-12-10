// SPDX-License-Identifier: MIT OR Apache-2.0
#pragma once

// OpenCV's camera geometry (findHomography, estimateAffinePartial2D,
// Rodrigues), from the header of the module that has it in the OpenCV being
// built against: `geometry` from OpenCV 5 on, calib3d before. CMakeLists.txt
// links the module by the same version test (ORBIS_OPENCV_GEOMETRY); the two
// change together. Once the oldest OpenCV supported is 5, files include
// <opencv2/geometry.hpp> directly and this header goes.

#include <opencv2/core/version.hpp>

#if CV_VERSION_MAJOR >= 5
#include <opencv2/geometry.hpp>
#else
#include <opencv2/calib3d.hpp>
#endif
