#include "marksheet_ocr/msocr.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>

struct msocr_context {
  uint32_t marker{MSOCR_API_VERSION};
};

namespace {
constexpr uint32_t kMaxDimension = 30000;
constexpr uint64_t kMaxPixels = 120000000;

bool valid_struct(uint32_t size, size_t expected, uint32_t version) noexcept {
  return size >= expected && version == MSOCR_API_VERSION;
}

bool valid_image(const msocr_image_view& image, size_t& bytes_per_pixel) noexcept {
  if (image.width == 0 || image.height == 0 ||
      image.width > kMaxDimension || image.height > kMaxDimension) return false;
  const uint64_t pixels = static_cast<uint64_t>(image.width) * image.height;
  if (pixels > kMaxPixels) return false;

  switch (image.format) {
    case MSOCR_PIXEL_GRAY8: bytes_per_pixel = 1; break;
    case MSOCR_PIXEL_RGB24: bytes_per_pixel = 3; break;
    case MSOCR_PIXEL_RGBA32: bytes_per_pixel = 4; break;
    default: return false;
  }
  const uint64_t min_stride = static_cast<uint64_t>(image.width) * bytes_per_pixel;
  if (image.stride_bytes < min_stride || image.data == nullptr) return false;
  const uint64_t required = static_cast<uint64_t>(image.stride_bytes) * image.height;
  return required <= image.data_size && required <= std::numeric_limits<size_t>::max();
}

uint8_t grayscale(const uint8_t* p, msocr_pixel_format format) noexcept {
  if (format == MSOCR_PIXEL_GRAY8) return p[0];
  // Integer approximation of Rec. 601 luma, avoiding floating point per pixel.
  return static_cast<uint8_t>((77u * p[0] + 150u * p[1] + 29u * p[2] + 128u) >> 8u);
}
} // namespace

extern "C" {

uint32_t msocr_get_api_version(void) { return MSOCR_API_VERSION; }
const char* msocr_get_version(void) { return "0.1.0"; }

msocr_status msocr_context_create(msocr_context** out_context) {
  if (out_context == nullptr) return MSOCR_ERROR_INVALID_ARGUMENT;
  *out_context = nullptr;
  try {
    *out_context = new msocr_context{};
    return MSOCR_STATUS_OK;
  } catch (const std::bad_alloc&) {
    return MSOCR_ERROR_OUT_OF_MEMORY;
  } catch (...) {
    return MSOCR_ERROR_INTERNAL;
  }
}

void msocr_context_destroy(msocr_context* context) { delete context; }

msocr_status msocr_omr_evaluate(
    msocr_context* context,
    const msocr_image_view* image,
    const msocr_rect* roi,
    const msocr_omr_options* options,
    msocr_omr_result* out_result) {
  if (context == nullptr || context->marker != MSOCR_API_VERSION ||
      image == nullptr || roi == nullptr || options == nullptr || out_result == nullptr)
    return MSOCR_ERROR_INVALID_ARGUMENT;
  if (!valid_struct(image->struct_size, sizeof(msocr_image_view), image->api_version) ||
      !valid_struct(options->struct_size, sizeof(msocr_omr_options), options->api_version) ||
      !valid_struct(out_result->struct_size, sizeof(msocr_omr_result), out_result->api_version))
    return MSOCR_ERROR_INVALID_ARGUMENT;

  if (!std::isfinite(roi->x) || !std::isfinite(roi->y) ||
      !std::isfinite(roi->width) || !std::isfinite(roi->height) ||
      roi->x < 0.0 || roi->y < 0.0 || roi->width <= 0.0 || roi->height <= 0.0 ||
      roi->x + roi->width > 1.0 || roi->y + roi->height > 1.0)
    return MSOCR_ERROR_INVALID_ARGUMENT;

  if (!std::isfinite(options->unmarked_ratio) || !std::isfinite(options->marked_ratio) ||
      !std::isfinite(options->inner_inset) ||
      options->unmarked_ratio < 0.0 || options->marked_ratio > 1.0 ||
      options->unmarked_ratio >= options->marked_ratio ||
      options->inner_inset < 0.0 || options->inner_inset >= 0.5)
    return MSOCR_ERROR_INVALID_ARGUMENT;

  size_t bpp = 0;
  if (!valid_image(*image, bpp)) return MSOCR_ERROR_INVALID_ARGUMENT;

  const double left = roi->x + roi->width * options->inner_inset;
  const double top = roi->y + roi->height * options->inner_inset;
  const double right = roi->x + roi->width * (1.0 - options->inner_inset);
  const double bottom = roi->y + roi->height * (1.0 - options->inner_inset);

  const uint32_t x0 = std::min(image->width, static_cast<uint32_t>(std::floor(left * image->width)));
  const uint32_t y0 = std::min(image->height, static_cast<uint32_t>(std::floor(top * image->height)));
  const uint32_t x1 = std::min(image->width, static_cast<uint32_t>(std::ceil(right * image->width)));
  const uint32_t y1 = std::min(image->height, static_cast<uint32_t>(std::ceil(bottom * image->height)));
  if (x1 <= x0 || y1 <= y0) return MSOCR_ERROR_INVALID_ARGUMENT;

  uint64_t sampled = 0;
  uint64_t ink = 0;
  for (uint32_t y = y0; y < y1; ++y) {
    const uint8_t* row = image->data + static_cast<size_t>(y) * image->stride_bytes;
    for (uint32_t x = x0; x < x1; ++x) {
      const uint8_t* pixel = row + static_cast<size_t>(x) * bpp;
      if (grayscale(pixel, image->format) < options->ink_threshold) ++ink;
      ++sampled;
    }
  }
  if (sampled == 0) return MSOCR_ERROR_INVALID_ARGUMENT;

  const double ratio = static_cast<double>(ink) / static_cast<double>(sampled);
  out_result->state = ratio <= options->unmarked_ratio ? MSOCR_MARK_UNMARKED
                    : ratio >= options->marked_ratio ? MSOCR_MARK_MARKED
                    : MSOCR_MARK_AMBIGUOUS;
  out_result->ink_ratio = ratio;
  out_result->sampled_pixels = sampled;
  out_result->ink_pixels = ink;
  return MSOCR_STATUS_OK;
}

} // extern "C"
