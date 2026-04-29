# Granula

Granula is a small C library for deterministic household bulk-solid storage analysis. It adapts granular-physics ideas (angle of repose, arching, ratholing, caking, segregation, headspace, scoop clearance, and shelf cascade risk) into practical pantry flow cards for dry goods such as rice, flour, cereal, coffee beans, pet food, birdseed, spices, and laundry powder.

This is a C library build. The `granula` executable is only a tiny smoke/demo wrapper; core logic lives in `granula.c` and `granula.h`.

## Library API

Primary types:

- `GranulaMaterial` — material profile: particle class/size, humidity affinity, dust, compressibility, cohesion, size spread, oiliness, fragility, angle of repose.
- `GranulaContainer` — container geometry and access profile: dimensions, fill height, mouth width, scoop size, shelf height/load, tray lip, scoop parking, wall friction, access mode.
- `GranulaContainerAnalysis` — derived geometry: fill ratio, headspace, mouth-to-particle ratio, aspect ratio, scoop clearance, outlet/neck risk, shelf cascade risk.
- `GranulaRiskScores` — risk scores from 0.0 to 1.0 for jamming/arching, ratholing/FIFO failure, caking, segregation, spill/avalanche, stale-zone, and overall risk.
- `GranulaFlowCard` — combined evaluation plus recommendations.

Key functions:

```c
GranulaMaterial granula_material(const char *name, GranulaParticleClass cls,
                                 double min_mm, double max_mm);
GranulaContainer granula_container(const char *name, double height_cm,
                                   double width_cm, double depth_cm,
                                   double mouth_width_cm, double fill_height_cm);
GranulaContainerAnalysis granula_analyze_container(const GranulaMaterial *m,
                                                    const GranulaContainer *c);
GranulaRiskScores granula_score_risks(const GranulaMaterial *m,
                                      const GranulaContainer *c,
                                      const GranulaContainerAnalysis *a);
GranulaFlowCard granula_evaluate(const GranulaMaterial *m, const GranulaContainer *c);
int granula_markdown_report(const GranulaFlowCard *card, char *buffer, size_t size);
```

## Build and test

```sh
make
make test
./granula --help
./granula
```

`make` builds both `libgranula.a` and the demo binary. `make test` compiles and runs the Greatest-based C test suite.

## Usage example

```c
#include "granula.h"
#include <stdio.h>

int main(void) {
    GranulaMaterial cereal = granula_material("cornflakes", GRANULA_PARTICLE_FLAKE, 8.0, 25.0);
    GranulaContainer box = granula_container("pour box", 30.0, 18.0, 8.0, 6.0, 28.0);
    box.access_mode = GRANULA_ACCESS_POUR;

    GranulaFlowCard card = granula_evaluate(&cereal, &box);
    char markdown[4096];
    granula_markdown_report(&card, markdown, sizeof(markdown));
    puts(markdown);
    return 0;
}
```

## Notes and limitations

Granula is a rule-of-thumb household design helper, not an industrial discrete element method simulator. Scores are deterministic approximations intended to compare container choices and flag likely failure modes; they are not safety certifications or exact physical predictions.
