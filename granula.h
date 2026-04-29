#ifndef GRANULA_H
#define GRANULA_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    GRANULA_PARTICLE_POWDER,
    GRANULA_PARTICLE_GRANULE,
    GRANULA_PARTICLE_FLAKE,
    GRANULA_PARTICLE_BEAN,
    GRANULA_PARTICLE_PELLET,
    GRANULA_PARTICLE_IRREGULAR_MIX
} GranulaParticleClass;

typedef enum {
    GRANULA_WALL_SMOOTH,
    GRANULA_WALL_NORMAL,
    GRANULA_WALL_ROUGH
} GranulaWallFriction;

typedef enum {
    GRANULA_ACCESS_SCOOP,
    GRANULA_ACCESS_POUR,
    GRANULA_ACCESS_DISPENSE
} GranulaAccessMode;

typedef enum {
    GRANULA_FLOW_FREE,
    GRANULA_FLOW_AVALANCHE_PRONE,
    GRANULA_FLOW_JAM_PRONE,
    GRANULA_FLOW_CAKING_PRONE,
    GRANULA_FLOW_SEGREGATION_PRONE,
    GRANULA_FLOW_FRAGILE_DUSTY,
    GRANULA_FLOW_MIXED
} GranulaFlowClass;

typedef enum {
    GRANULA_RISK_LOW,
    GRANULA_RISK_MEDIUM,
    GRANULA_RISK_HIGH
} GranulaRiskLevel;

typedef struct {
    char name[64];
    GranulaParticleClass particle_class;
    double particle_min_mm;
    double particle_max_mm;
    double dust_fraction;       /* 0..1 */
    double humidity_affinity;   /* 0..1 hygroscopic/caking tendency */
    double oiliness;            /* 0..1 */
    double fragility;           /* 0..1 */
    double compressibility;     /* 0..1 */
    double cohesion;            /* 0..1 */
    double size_spread;         /* 0..1 mixed sizes/fines */
    double angle_of_repose_deg; /* 0 lets Granula choose a default */
} GranulaMaterial;

typedef struct {
    char name[64];
    double height_cm;
    double width_cm;
    double depth_cm;
    double mouth_width_cm;
    double fill_height_cm;
    double scoop_width_cm;
    double scoop_depth_cm;
    double shelf_height_cm;
    double shelf_load_kg;
    int has_tray_lip;
    int has_scoop_parking;
    int stacked_or_tilted;
    GranulaWallFriction wall_friction;
    GranulaAccessMode access_mode;
} GranulaContainer;

typedef struct {
    double fill_ratio;
    double headspace_cm;
    double mouth_ratio;
    double aspect_ratio;
    double scoop_clearance_cm;
    double outlet_neck_risk;
    double shelf_cascade_risk;
} GranulaContainerAnalysis;

typedef struct {
    double jamming_arching;
    double rathole_fifo;
    double caking;
    double segregation;
    double spill_avalanche;
    double stale_zone;
    double overall;
} GranulaRiskScores;

typedef struct {
    GranulaMaterial material;
    GranulaContainer container;
    GranulaContainerAnalysis analysis;
    GranulaRiskScores risks;
    GranulaFlowClass flow_class;
    double recommended_fill_ratio;
    char container_choice[160];
    char fill_line[160];
    char scoop_strategy[160];
    char rotation_ritual[160];
    char humidity_warning[160];
    char decanting_advice[160];
} GranulaFlowCard;

GranulaMaterial granula_material(const char *name, GranulaParticleClass particle_class,
                                  double min_mm, double max_mm);
GranulaContainer granula_container(const char *name, double height_cm, double width_cm,
                                    double depth_cm, double mouth_width_cm,
                                    double fill_height_cm);

double granula_clamp(double value, double lo, double hi);
double granula_angle_of_repose(const GranulaMaterial *m);
const char *granula_flow_class_name(GranulaFlowClass c);
const char *granula_risk_level_name(GranulaRiskLevel l);
GranulaRiskLevel granula_risk_level(double score);

GranulaContainerAnalysis granula_analyze_container(const GranulaMaterial *m,
                                                    const GranulaContainer *c);
GranulaRiskScores granula_score_risks(const GranulaMaterial *m,
                                      const GranulaContainer *c,
                                      const GranulaContainerAnalysis *a);
GranulaFlowClass granula_classify_flow(const GranulaMaterial *m,
                                       const GranulaRiskScores *r);
GranulaFlowCard granula_evaluate(const GranulaMaterial *m, const GranulaContainer *c);

int granula_markdown_report(const GranulaFlowCard *card, char *buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif /* GRANULA_H */
