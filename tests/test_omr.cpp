#include "marksheet_ocr/msocr.h"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
  msocr_context* context = nullptr;
  assert(msocr_context_create(&context) == MSOCR_STATUS_OK);
  assert(context != nullptr);
  assert(msocr_get_api_version() == MSOCR_API_VERSION);

  constexpr uint32_t width = 20;
  constexpr uint32_t height = 20;
  std::vector<uint8_t> pixels(width * height, 255);
  msocr_image_view image{
    sizeof(msocr_image_view), MSOCR_API_VERSION, width, height, width,
    MSOCR_PIXEL_GRAY8, pixels.data(), pixels.size()
  };
  msocr_rect roi{0.0, 0.0, 1.0, 1.0};
  msocr_omr_options options{
    sizeof(msocr_omr_options), MSOCR_API_VERSION, 128, 0.02, 0.20, 0.10
  };
  msocr_omr_result result{};
  result.struct_size = sizeof(msocr_omr_result);
  result.api_version = MSOCR_API_VERSION;

  assert(msocr_omr_evaluate(context, &image, &roi, &options, &result) == MSOCR_STATUS_OK);
  assert(result.state == MSOCR_MARK_UNMARKED);
  assert(result.sampled_pixels == 400);
  assert(result.ink_pixels == 0);

  for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = (i < 200) ? 0 : 255;
  assert(msocr_omr_evaluate(context, &image, &roi, &options, &result) == MSOCR_STATUS_OK);
  assert(result.state == MSOCR_MARK_AMBIGUOUS);

  for (auto& p : pixels) p = 0;
  assert(msocr_omr_evaluate(context, &image, &roi, &options, &result) == MSOCR_STATUS_OK);
  assert(result.state == MSOCR_MARK_MARKED);
  assert(result.ink_ratio == 1.0);

  msocr_rect invalid_roi{0.9, 0.9, 0.2, 0.2};
  assert(msocr_omr_evaluate(context, &image, &invalid_roi, &options, &result)
         == MSOCR_ERROR_INVALID_ARGUMENT);

  image.stride_bytes = 1;
  assert(msocr_omr_evaluate(context, &image, &roi, &options, &result)
         == MSOCR_ERROR_INVALID_ARGUMENT);

  msocr_context_destroy(context);
  return 0;
}
