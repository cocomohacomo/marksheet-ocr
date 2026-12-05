#ifndef MARKSHEET_OCR_MSOCR_H
#define MARKSHEET_OCR_MSOCR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(MSOCR_BUILDING_LIBRARY) && defined(MSOCR_SHARED)
  #define MSOCR_API __declspec(dllexport)
#elif defined(_WIN32) && defined(MSOCR_SHARED)
  #define MSOCR_API __declspec(dllimport)
#elif defined(__GNUC__) && defined(MSOCR_SHARED)
  #define MSOCR_API __attribute__((visibility("default")))
#else
  #define MSOCR_API
#endif

#define MSOCR_API_VERSION 1u

typedef struct msocr_context msocr_context;

typedef enum msocr_status {
  MSOCR_STATUS_OK = 0,
  MSOCR_ERROR_INVALID_ARGUMENT = 1,
  MSOCR_ERROR_UNSUPPORTED_FORMAT = 2,
  MSOCR_ERROR_OUT_OF_MEMORY = 3,
  MSOCR_ERROR_INTERNAL = 255
} msocr_status;

typedef enum msocr_pixel_format {
  MSOCR_PIXEL_GRAY8 = 1,
  MSOCR_PIXEL_RGB24 = 2,
  MSOCR_PIXEL_RGBA32 = 3
} msocr_pixel_format;

typedef enum msocr_mark_state {
  MSOCR_MARK_UNMARKED = 0,
  MSOCR_MARK_MARKED = 1,
  MSOCR_MARK_AMBIGUOUS = 2
} msocr_mark_state;

typedef struct msocr_image_view {
  uint32_t struct_size;
  uint32_t api_version;
  uint32_t width;
  uint32_t height;
  uint32_t stride_bytes;
  msocr_pixel_format format;
  const uint8_t* data;
  size_t data_size;
} msocr_image_view;

typedef struct msocr_rect {
  double x;
  double y;
  double width;
  double height;
} msocr_rect;

typedef struct msocr_omr_options {
  uint32_t struct_size;
  uint32_t api_version;
  /* Pixels darker than this grayscale value count as ink. */
  uint8_t ink_threshold;
  /* Ratios are in [0, 1], and must satisfy marked_ratio > unmarked_ratio. */
  double unmarked_ratio;
  double marked_ratio;
  /* Fractional inset applied on each side of the ROI to avoid printed borders. */
  double inner_inset;
} msocr_omr_options;

typedef struct msocr_omr_result {
  uint32_t struct_size;
  uint32_t api_version;
  msocr_mark_state state;
  double ink_ratio;
  uint64_t sampled_pixels;
  uint64_t ink_pixels;
} msocr_omr_result;

MSOCR_API uint32_t msocr_get_api_version(void);
MSOCR_API const char* msocr_get_version(void);
MSOCR_API msocr_status msocr_context_create(msocr_context** out_context);
MSOCR_API void msocr_context_destroy(msocr_context* context);

/*
 * Evaluates the dark-pixel occupancy of a normalized ROI.
 * The image buffer remains owned by the caller and must stay valid for the call.
 * Rect coordinates use a top-left origin and normalized page units [0, 1].
 */
MSOCR_API msocr_status msocr_omr_evaluate(
    msocr_context* context,
    const msocr_image_view* image,
    const msocr_rect* roi,
    const msocr_omr_options* options,
    msocr_omr_result* out_result);

#ifdef __cplusplus
}
#endif

#endif
