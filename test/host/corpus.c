/* Audio regression runner (DESIGN.md §14.1): runs the detector over labeled recordings.
 *
 * Usage: corpus LABELS.csv [--verbose]
 * LABELS.csv columns: file,size,hpos,vpos,expected,first_onset,second_onset,mph,drop_frame
 *   expected      break | indeterminate | none
 *   first_onset, second_onset  labeled onset sample indices (break, indeterminate)
 *   mph           true speed for break rows; the reading must be within ±1
 *   drop_frame    optional 20 ms frame index removed to simulate a dropped frame
 * WAV files are 16 kHz mono 16-bit PCM, relative to the labels file. Exits non-zero if any
 * row fails. Onset errors over 1 ms count as failures (DESIGN.md §6.5). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "break_detect.h"
#include "speed.h"
#include "table_geometry.h"

#define RATE 16000u
#define FRAME 320u
#define MAX_ONSET_ERROR 16  /* samples, 1 ms */

static int16_t *prv_read_wav(const char *path, size_t *count) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    return NULL;
  }
  unsigned char h[12];
  int16_t *pcm = NULL;
  int ok = fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVE", 4);
  int fmt_ok = 0;
  while (ok) {
    unsigned char c[8];
    if (fread(c, 1, 8, f) != 8) {
      break;
    }
    uint32_t size = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
    if (!memcmp(c, "fmt ", 4)) {
      unsigned char fmt[16];
      if (size < 16 || fread(fmt, 1, 16, f) != 16) {
        break;
      }
      uint32_t rate = fmt[4] | fmt[5] << 8 | fmt[6] << 16 | (uint32_t)fmt[7] << 24;
      fmt_ok = fmt[0] == 1 && fmt[2] == 1 && rate == RATE && fmt[14] == 16;
      fseek(f, (long)(size - 16 + (size & 1)), SEEK_CUR);
    } else if (!memcmp(c, "data", 4) && fmt_ok) {
      *count = size / 2;
      pcm = malloc(size);
      if (pcm && fread(pcm, 2, *count, f) != *count) {
        free(pcm);
        pcm = NULL;
      }
      break;
    } else {
      fseek(f, (long)(size + (size & 1)), SEEK_CUR);
    }
  }
  fclose(f);
  return pcm;
}

static long prv_field(char **cursor, char *out, size_t out_len) {
  char *p = *cursor;
  size_t n = strcspn(p, ",\r\n");
  snprintf(out, out_len, "%.*s", (int)n, p);
  *cursor = p + n + (p[n] == ',' ? 1 : 0);
  return out[0] ? strtol(out, NULL, 10) : -1;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: %s LABELS.csv [--verbose]\n", argv[0]);
    return 2;
  }
  int verbose = argc > 2 && !strcmp(argv[2], "--verbose");
  FILE *labels = fopen(argv[1], "r");
  if (!labels) {
    perror(argv[1]);
    return 2;
  }
  char dir[512];
  snprintf(dir, sizeof(dir), "%s", argv[1]);
  char *slash = strrchr(dir, '/');
  if (slash) {
    slash[1] = '\0';
  } else {
    dir[0] = '\0';
  }

  char line[1024];
  int rows = 0, failures = 0, breaks = 0, detected = 0;
  long max_error = 0;
  double sum_error = 0;
  if (!fgets(line, sizeof(line), labels)) {
    fprintf(stderr, "empty labels file\n");
    return 2;
  }
  while (fgets(line, sizeof(line), labels)) {
    char file[256], expected[32], tmp[64], path[800];
    char *c = line;
    prv_field(&c, file, sizeof(file));
    if (!file[0]) {
      continue;
    }
    TableSetup setup;
    setup.size = (uint8_t)prv_field(&c, tmp, sizeof(tmp));
    setup.hpos = (uint8_t)prv_field(&c, tmp, sizeof(tmp));
    setup.vpos = (uint8_t)prv_field(&c, tmp, sizeof(tmp));
    prv_field(&c, expected, sizeof(expected));
    long first = prv_field(&c, tmp, sizeof(tmp));
    long second = prv_field(&c, tmp, sizeof(tmp));
    long mph = prv_field(&c, tmp, sizeof(tmp));
    long drop = prv_field(&c, tmp, sizeof(tmp));
    rows++;

    snprintf(path, sizeof(path), "%s%s", dir, file);
    size_t count = 0;
    int16_t *pcm = prv_read_wav(path, &count);
    if (!pcm) {
      printf("FAIL %s: cannot read a 16 kHz mono 16-bit WAV\n", file);
      failures++;
      continue;
    }
    BreakGeometry g = geo_compute(&setup);
    BdDetector d;
    BdConfig cfg = {RATE, bd_default_tuning()};
    bd_init(&d, &cfg);
    uint32_t lo, hi;
    speed_window(&g, RATE, &lo, &hi);
    bd_set_window(&d, lo, hi);
    BdEvent ev = {BD_NONE, 0, 0};
    for (size_t f = 0; f * FRAME < count && ev.type != BD_BREAK && ev.type != BD_INDETERMINATE;
         f++) {
      size_t n = count - f * FRAME < FRAME ? count - f * FRAME : FRAME;
      if ((long)f == drop) {
        bd_mark_discontinuity(&d);
        continue;
      }
      ev = bd_process(&d, pcm + f * FRAME, n);
    }
    free(pcm);

    const char *got = ev.type == BD_BREAK           ? "break"
                      : ev.type == BD_INDETERMINATE ? "indeterminate"
                                                    : "none";
    int ok = !strcmp(got, expected);
    char detail[160] = "";
    if (ev.type == BD_BREAK || ev.type == BD_INDETERMINATE) {
      long e1 = first >= 0 ? (long)ev.first_onset - first : 0;
      long e2 = second >= 0 ? (long)ev.second_onset - second : 0;
      long worst = labs(e1) > labs(e2) ? labs(e1) : labs(e2);
      /* After a dropped frame, later indices are short by one frame; only breaks are timed. */
      if (first >= 0 && ev.type == BD_BREAK) {
        ok = ok && worst <= MAX_ONSET_ERROR;
        if (worst > max_error) {
          max_error = worst;
        }
        sum_error += (double)labs(e2 - e1);
      }
      uint8_t shown = speed_display(
          speed_mm_per_s(&g, (uint32_t)(ev.second_onset - ev.first_onset), RATE), UNIT_MPH);
      if (ev.type == BD_BREAK && mph >= 0) {
        ok = ok && labs((long)shown - mph) <= 1;
      }
      snprintf(detail, sizeof(detail), " onset errors %+ld %+ld samples, reads %u mph", e1, e2,
               shown);
    }
    if (!strcmp(expected, "break")) {
      breaks++;
      detected += ev.type == BD_BREAK;
    }
    if (!ok) {
      failures++;
    }
    if (!ok || verbose) {
      printf("%s %s: expected %s, got %s%s\n", ok ? "ok  " : "FAIL", file, expected, got, detail);
    }
  }
  fclose(labels);
  printf("%d recordings, %d failures; breaks detected %d/%d; max onset error %.2f ms; "
         "mean interval error %.2f ms\n",
         rows, failures, detected, breaks, max_error / 16.0,
         detected ? sum_error / detected / 16.0 : 0.0);
  return failures ? 1 : 0;
}
