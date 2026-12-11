#include "free_mode.h"
#include "grid_mode.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  int mode;
  if (argc < 2) {
    printf("Usage: %s <integer (handsdown mode enum)>\n", argv[0]);
    return EXIT_FAILURE;
  };
  mode = atoi(argv[1]);
  switch (mode) {
  case FREE_MODE:
    printf("running free-mode\n");
    free_mode();
    break;
  case FOUR_WAY_GRID_MODE:
    printf("running four-way-grid-mode\n");
    grid_mode_four_way_rec_split();
    break;
  case QWERTY_GRID_MODE:
    printf("running querty-grid-mode\n");
    mode_grid_large();
    break;
  default:
    printf("unknown mode failure: %d\n", mode);
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
