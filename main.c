#include "granula.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        printf("Usage: %s [--help]\n", argv[0]);
        printf("Builds a sample Granula pantry flow card using the C library.\n");
        return 0;
    }

    GranulaMaterial flour = granula_material("all-purpose flour", GRANULA_PARTICLE_POWDER, 0.02, 0.20);
    flour.humidity_affinity = 0.85;
    flour.cohesion = 0.75;

    GranulaContainer jar = granula_container("tall narrow jar", 32.0, 12.0, 12.0, 8.0, 29.0);
    jar.wall_friction = GRANULA_WALL_ROUGH;
    jar.scoop_width_cm = 9.0;
    jar.shelf_height_cm = 165.0;

    GranulaFlowCard card = granula_evaluate(&flour, &jar);
    char report[4096];
    granula_markdown_report(&card, report, sizeof(report));
    printf("%s", report);
    return 0;
}
