#include "marksheet_ocr/msocr.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { \
  std::fprintf(stderr, "CHECK failed at %s:%d: %s\\n", __FILE__, __LINE__, #expr); \
  std::exit(1); \
} } while (false)

int main() {
  msocr_context* context = nullptr;
  CHECK(msocr_context_create(&context) == MSOCR_STATUS_OK);
  CHECK(context != nullptr);
  CHECK(msocr_get_api_version() == MSOCR_API_VERSION);

  constexpr uint32_t width = 20;
  constexpr uint32_t height = 20;
  std::vector<uint8_t> pixels(width * height, 255);
  msocr_image_view image{
    sizeof(msocr_image_view), MSOCR_API_VERSION, width, height, width,
    MSOCR_PIXEL_GRAY8, pixels.data(), pixels.size()
  };
  msocr_rect roi{0.0, 0.0, 1.0, 1.0};
  msocr_omr_options options{
    sizeof(msocr_omr_options), MSOCR_API_VERSION, 128, 0.20, 0.80, 0.10
  };
  msocr_omr_result result{};
  result.struct_size = sizeof(msocr_omr_result);
  result.api_version = MSOCR_API_VERSION;

  CHECK(msocr_omr_evaluate(context, &image, &roi, &options, &result) == MSOCR_STATUS_OK);
  CHECK(result.state == MSOCR_MARK_UNMARKED);
  CHECK(result.sampled_pixels == 400);
  CHECK(result.ink_pixels == 0);

  for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = (i < 200) ? 0 : 255;
  CHECK(msocr_omr_evaluate(context, &image, &roi, &options, &result) == MSOCR_STATUS_OK);
  CHECK(result.state == MSOCR_MARK_AMBIGUOUS);

  for (auto& p : pixels) p = 0;
  CHECK(msocr_omr_evaluate(context, &image, &roi, &options, &result) == MSOCR_STATUS_OK);
  CHECK(result.state == MSOCR_MARK_MARKED);
  CHECK(result.ink_ratio == 1.0);

  msocr_rect invalid_roi{0.9, 0.9, 0.2, 0.2};
  CHECK(msocr_omr_evaluate(context, &image, &invalid_roi, &options, &result)
        == MSOCR_ERROR_INVALID_ARGUMENT);

  image.stride_bytes = 1;
  CHECK(msocr_omr_evaluate(context, &image, &roi, &options, &result)
        == MSOCR_ERROR_INVALID_ARGUMENT);

  msocr_context_destroy(context);
  return 0;
}
