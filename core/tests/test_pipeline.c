#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "image.h"
#include "preprocessing.h"

int main(void) {
  const char* input_path = "resources/png/standard.png";
  const char* output_path = "resources/pipeline_out.png";

  int rc = EXIT_FAILURE;

  PcbImage* img = NULL;
  PcbImage* scaled_img = NULL;
  PcbImage* grayscaled_img = NULL;
  PcbImage* blurred_img = NULL;

  printf("[CORE] Full pipeline test: %s\n\n", input_path);

  struct timespec pipeline_start, pipeline_end;
  clock_gettime(CLOCK_MONOTONIC, &pipeline_start);

  // 1. Loading
  double load_t;
  TIME_EXEC(img = image_load(input_path), load_t);

  if (!img) {
    printf("[CORE] Failed to load %s\n", input_path);
    goto cleanup;
  }

  // 2. Downscaling
  double scaled_t;
  TIME_EXEC(scaled_img = preprocess_downscale(img, 1200), scaled_t);

  if (!scaled_img) {
    printf("[CORE] Downscaling failed\n");
    goto cleanup;
  }

  // 3. Grayscaling
  double gray_t;
  TIME_EXEC(grayscaled_img = preprocess_grayscale(scaled_img), gray_t);

  if (!grayscaled_img) {
    printf("[CORE] Grayscaling failed\n");
    goto cleanup;
  }

  // 4. Gaussian blurring
  double blur_t;
  TIME_EXEC(blurred_img = preprocess_gaussian_blur(grayscaled_img), blur_t);

  if (!blurred_img) {
    printf("[CORE] Blurring failed\n");
    goto cleanup;
  }

  // 5. Saving
  int saved = 0;
  double save_t;

  TIME_EXEC(saved = image_save_png(blurred_img, output_path), save_t);

  clock_gettime(CLOCK_MONOTONIC, &pipeline_end);
  double total_t = get_elapsed_ms(pipeline_start, pipeline_end);

  // Stats
  printf("[Load]:  %.3f ms\n", load_t);
  printf("[Scale]: %.3f ms\n", scaled_t);
  printf("[Gray]:  %.3f ms\n", gray_t);
  printf("[Blur]:  %.3f ms\n", blur_t);
  printf("[Save]:  %.3f ms\n", save_t);
  printf("[TOTAL PIPELINE]: %.3f ms\n", total_t);

  if (!saved) {
    printf("[CORE] Save failed\n");
    goto cleanup;
  }

  rc = EXIT_SUCCESS;

cleanup:
  image_free(img);
  image_free(scaled_img);
  image_free(grayscaled_img);
  image_free(blurred_img);

  return rc;
}
