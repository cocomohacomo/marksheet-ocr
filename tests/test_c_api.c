#include "marksheet_ocr/msocr.h"

int main(void) {
  msocr_context* context = 0;
  if (msocr_get_api_version() != MSOCR_API_VERSION) return 1;
  if (msocr_context_create(&context) != MSOCR_STATUS_OK) return 2;
  if (context == 0) return 3;
  msocr_context_destroy(context);
  return 0;
}
