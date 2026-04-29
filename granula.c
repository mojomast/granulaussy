#include "granula.h"

#include <stdio.h>
#include <string.h>

static void copy_text(char *dst, size_t n, const char *src) {
    if (!dst || n == 0) return;
    if (!src) src = "";
    snprintf(dst, n, "%s", src);
}

static double maxd(double a, double b) { return a > b ? a : b; }
static double mind(double a, double b) { return a < b ? a : b; }

static double wall_factor(GranulaWallFriction w) {
    if (w == GRANULA_WALL_SMOOTH) return 0.25;
    if (w == GRANULA_WALL_ROUGH) return 0.9;
    return 0.55;
}

GranulaMaterial granula_material(const char *name, GranulaParticleClass particle_class,
                                  double min_mm, double max_mm) {
    GranulaMaterial m;
    memset(&m, 0, sizeof(m));
    copy_text(m.name, sizeof(m.name), name && *name ? name : "bulk material");
    m.particle_class = particle_class;
    m.particle_min_mm = min_mm > 0 ? min_mm : 0.05;
    m.particle_max_mm = max_mm >= m.particle_min_mm ? max_mm : m.particle_min_mm;
    m.angle_of_repose_deg = 0.0;

    switch (particle_class) {
        case GRANULA_PARTICLE_POWDER:
            m.dust_fraction = 0.75; m.humidity_affinity = 0.70; m.compressibility = 0.70;
            m.cohesion = 0.65; m.size_spread = 0.25; m.fragility = 0.15; break;
        case GRANULA_PARTICLE_GRANULE:
            m.dust_fraction = 0.20; m.humidity_affinity = 0.30; m.compressibility = 0.25;
            m.cohesion = 0.20; m.size_spread = 0.25; m.fragility = 0.10; break;
        case GRANULA_PARTICLE_FLAKE:
            m.dust_fraction = 0.35; m.humidity_affinity = 0.35; m.compressibility = 0.55;
            m.cohesion = 0.25; m.size_spread = 0.55; m.fragility = 0.75; break;
        case GRANULA_PARTICLE_BEAN:
            m.dust_fraction = 0.05; m.humidity_affinity = 0.15; m.compressibility = 0.10;
            m.cohesion = 0.08; m.size_spread = 0.15; m.oiliness = 0.20; m.fragility = 0.05; break;
        case GRANULA_PARTICLE_PELLET:
            m.dust_fraction = 0.18; m.humidity_affinity = 0.25; m.compressibility = 0.18;
            m.cohesion = 0.15; m.size_spread = 0.35; m.fragility = 0.20; break;
        case GRANULA_PARTICLE_IRREGULAR_MIX:
        default:
            m.dust_fraction = 0.35; m.humidity_affinity = 0.35; m.compressibility = 0.35;
            m.cohesion = 0.35; m.size_spread = 0.80; m.fragility = 0.25; break;
    }
    return m;
}

GranulaContainer granula_container(const char *name, double height_cm, double width_cm,
                                    double depth_cm, double mouth_width_cm,
                                    double fill_height_cm) {
    GranulaContainer c;
    memset(&c, 0, sizeof(c));
    copy_text(c.name, sizeof(c.name), name && *name ? name : "container");
    c.height_cm = height_cm > 0 ? height_cm : 1.0;
    c.width_cm = width_cm > 0 ? width_cm : 1.0;
    c.depth_cm = depth_cm > 0 ? depth_cm : c.width_cm;
    c.mouth_width_cm = mouth_width_cm > 0 ? mouth_width_cm : c.width_cm;
    c.fill_height_cm = fill_height_cm >= 0 ? fill_height_cm : 0.0;
    c.scoop_width_cm = 8.0;
    c.scoop_depth_cm = 12.0;
    c.shelf_height_cm = 120.0;
    c.shelf_load_kg = 2.0;
    c.wall_friction = GRANULA_WALL_NORMAL;
    c.access_mode = GRANULA_ACCESS_SCOOP;
    return c;
}

double granula_clamp(double value, double lo, double hi) {
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

double granula_angle_of_repose(const GranulaMaterial *m) {
    if (!m) return 35.0;
    if (m->angle_of_repose_deg > 0.0) return m->angle_of_repose_deg;
    switch (m->particle_class) {
        case GRANULA_PARTICLE_POWDER: return 45.0 + 8.0 * m->cohesion;
        case GRANULA_PARTICLE_GRANULE: return 34.0 + 5.0 * m->cohesion;
        case GRANULA_PARTICLE_FLAKE: return 42.0 + 4.0 * m->fragility;
        case GRANULA_PARTICLE_BEAN: return 27.0 + 3.0 * m->oiliness;
        case GRANULA_PARTICLE_PELLET: return 31.0 + 5.0 * m->size_spread;
        case GRANULA_PARTICLE_IRREGULAR_MIX: default: return 38.0 + 6.0 * m->size_spread;
    }
}

const char *granula_flow_class_name(GranulaFlowClass c) {
    switch (c) {
        case GRANULA_FLOW_FREE: return "free-flowing";
        case GRANULA_FLOW_AVALANCHE_PRONE: return "avalanche-prone";
        case GRANULA_FLOW_JAM_PRONE: return "jam-prone";
        case GRANULA_FLOW_CAKING_PRONE: return "caking-prone";
        case GRANULA_FLOW_SEGREGATION_PRONE: return "segregation-prone";
        case GRANULA_FLOW_FRAGILE_DUSTY: return "fragile/dusty";
        case GRANULA_FLOW_MIXED: default: return "mixed";
    }
}

const char *granula_risk_level_name(GranulaRiskLevel l) {
    switch (l) {
        case GRANULA_RISK_LOW: return "low";
        case GRANULA_RISK_MEDIUM: return "medium";
        case GRANULA_RISK_HIGH: default: return "high";
    }
}

GranulaRiskLevel granula_risk_level(double score) {
    if (score >= 0.66) return GRANULA_RISK_HIGH;
    if (score >= 0.34) return GRANULA_RISK_MEDIUM;
    return GRANULA_RISK_LOW;
}

GranulaContainerAnalysis granula_analyze_container(const GranulaMaterial *m,
                                                    const GranulaContainer *c) {
    GranulaContainerAnalysis a;
    double largest_mm = m ? m->particle_max_mm : 1.0;
    memset(&a, 0, sizeof(a));
    if (!c) return a;
    a.fill_ratio = granula_clamp(c->fill_height_cm / maxd(c->height_cm, 0.001), 0.0, 1.5);
    a.headspace_cm = maxd(0.0, c->height_cm - c->fill_height_cm);
    a.mouth_ratio = (c->mouth_width_cm * 10.0) / maxd(largest_mm, 0.001);
    a.aspect_ratio = c->height_cm / maxd(mind(c->width_cm, c->depth_cm), 0.001);
    a.scoop_clearance_cm = c->mouth_width_cm - maxd(c->scoop_width_cm, c->scoop_depth_cm * 0.55);
    a.outlet_neck_risk = granula_clamp((8.0 - a.mouth_ratio) / 8.0, 0.0, 1.0);
    if (c->mouth_width_cm < c->width_cm * 0.55) a.outlet_neck_risk += 0.18;
    if (m && (m->cohesion > 0.45 || m->humidity_affinity > 0.55)) a.outlet_neck_risk += 0.12;
    a.outlet_neck_risk = granula_clamp(a.outlet_neck_risk, 0.0, 1.0);
    a.shelf_cascade_risk = 0.0;
    a.shelf_cascade_risk += c->shelf_height_cm > 150.0 ? 0.25 : 0.0;
    a.shelf_cascade_risk += c->shelf_load_kg > 5.0 ? 0.25 : 0.0;
    a.shelf_cascade_risk += c->stacked_or_tilted ? 0.30 : 0.0;
    a.shelf_cascade_risk += c->has_tray_lip ? -0.15 : 0.10;
    a.shelf_cascade_risk += a.fill_ratio > 0.9 ? 0.10 : 0.0;
    a.shelf_cascade_risk = granula_clamp(a.shelf_cascade_risk, 0.0, 1.0);
    return a;
}

GranulaRiskScores granula_score_risks(const GranulaMaterial *m,
                                      const GranulaContainer *c,
                                      const GranulaContainerAnalysis *a) {
    GranulaRiskScores r;
    double angle, head_need, tall_narrow, access_center, humidity_exposure;
    memset(&r, 0, sizeof(r));
    if (!m || !c || !a) return r;
    angle = granula_angle_of_repose(m);
    head_need = 2.0 + c->mouth_width_cm * (angle / 90.0) * 0.45;
    tall_narrow = granula_clamp((a->aspect_ratio - 1.6) / 2.0, 0.0, 1.0);
    access_center = c->access_mode == GRANULA_ACCESS_SCOOP ? 0.75 : 0.45;
    humidity_exposure = c->has_tray_lip ? 0.35 : 0.60;

    r.jamming_arching = granula_clamp(a->outlet_neck_risk + 0.35 * m->cohesion + 0.20 * m->compressibility, 0.0, 1.0);
    r.rathole_fifo = granula_clamp(0.55 * tall_narrow + 0.30 * wall_factor(c->wall_friction) + 0.20 * access_center + 0.15 * a->fill_ratio, 0.0, 1.0);
    r.caking = granula_clamp(0.55 * m->humidity_affinity + 0.20 * m->cohesion + 0.15 * humidity_exposure + 0.10 * m->oiliness, 0.0, 1.0);
    r.segregation = granula_clamp(0.55 * m->size_spread + 0.25 * m->dust_fraction + 0.15 * (c->access_mode == GRANULA_ACCESS_POUR ? 1.0 : 0.3) + 0.10 * a->fill_ratio, 0.0, 1.0);
    r.spill_avalanche = granula_clamp((head_need - a->headspace_cm) / maxd(head_need, 0.001) + 0.25 * a->fill_ratio + 0.20 * (c->access_mode == GRANULA_ACCESS_POUR ? 1.0 : 0.0) + 0.15 * a->shelf_cascade_risk - 0.15 * c->has_tray_lip, 0.0, 1.0);
    r.stale_zone = granula_clamp(0.50 * r.rathole_fifo + 0.25 * tall_narrow + 0.20 * wall_factor(c->wall_friction) + 0.15 * (a->fill_ratio > 0.8 ? 1.0 : 0.0), 0.0, 1.0);
    r.overall = r.jamming_arching;
    if (r.rathole_fifo > r.overall) r.overall = r.rathole_fifo;
    if (r.caking > r.overall) r.overall = r.caking;
    if (r.segregation > r.overall) r.overall = r.segregation;
    if (r.spill_avalanche > r.overall) r.overall = r.spill_avalanche;
    if (r.stale_zone > r.overall) r.overall = r.stale_zone;
    return r;
}

GranulaFlowClass granula_classify_flow(const GranulaMaterial *m,
                                       const GranulaRiskScores *r) {
    double best;
    GranulaFlowClass cls = GRANULA_FLOW_FREE;
    if (!m || !r) return GRANULA_FLOW_MIXED;
    best = 0.40;
    if (r->spill_avalanche > best) { best = r->spill_avalanche; cls = GRANULA_FLOW_AVALANCHE_PRONE; }
    if (r->jamming_arching > best) { best = r->jamming_arching; cls = GRANULA_FLOW_JAM_PRONE; }
    if (r->caking > best) { best = r->caking; cls = GRANULA_FLOW_CAKING_PRONE; }
    if (r->segregation > best) { best = r->segregation; cls = GRANULA_FLOW_SEGREGATION_PRONE; }
    if ((m->fragility + m->dust_fraction) > 1.05 && best < 0.70) cls = GRANULA_FLOW_FRAGILE_DUSTY;
    if (r->overall > 0.70 && r->segregation > 0.55 && r->caking > 0.55) cls = GRANULA_FLOW_MIXED;
    return cls;
}

GranulaFlowCard granula_evaluate(const GranulaMaterial *m, const GranulaContainer *c) {
    GranulaFlowCard card;
    memset(&card, 0, sizeof(card));
    if (m) card.material = *m;
    if (c) card.container = *c;
    card.analysis = granula_analyze_container(&card.material, &card.container);
    card.risks = granula_score_risks(&card.material, &card.container, &card.analysis);
    card.flow_class = granula_classify_flow(&card.material, &card.risks);
    card.recommended_fill_ratio = granula_clamp(0.88 - 0.24 * card.risks.spill_avalanche - 0.12 * card.risks.rathole_fifo - 0.10 * card.risks.caking, 0.50, 0.90);

    if (card.risks.jamming_arching >= 0.55)
        copy_text(card.container_choice, sizeof(card.container_choice), "Use a wider-mouth, shorter bin; avoid narrow spouts and necked jars.");
    else if (card.risks.rathole_fifo >= 0.55)
        copy_text(card.container_choice, sizeof(card.container_choice), "Prefer a shallow rectangular bin with smooth walls for mass movement.");
    else
        copy_text(card.container_choice, sizeof(card.container_choice), "Current geometry is broadly compatible; keep walls smooth and visible.");

    snprintf(card.fill_line, sizeof(card.fill_line), "Fill to about %.0f%% of container height, leaving %.1f cm headspace.", card.recommended_fill_ratio * 100.0, card.container.height_cm * (1.0 - card.recommended_fill_ratio));

    if (card.analysis.scoop_clearance_cm < 1.0)
        copy_text(card.scoop_strategy, sizeof(card.scoop_strategy), "Use a narrower scoop or park it outside/on a hook so it does not bury or jam.");
    else if (!card.container.has_scoop_parking)
        copy_text(card.scoop_strategy, sizeof(card.scoop_strategy), "Add scoop parking above the fill line to keep the scoop clean and findable.");
    else
        copy_text(card.scoop_strategy, sizeof(card.scoop_strategy), "Scoop clearance and parking are acceptable.");

    if (card.risks.rathole_fifo >= 0.50 || card.risks.stale_zone >= 0.50)
        copy_text(card.rotation_ritual, sizeof(card.rotation_ritual), "Before refilling, empty or stir the wall material into the center; label first-in-first-out.");
    else
        copy_text(card.rotation_ritual, sizeof(card.rotation_ritual), "Top off only after checking the bottom layer; simple FIFO label is sufficient.");

    if (card.risks.caking >= 0.55)
        copy_text(card.humidity_warning, sizeof(card.humidity_warning), "High caking risk: use airtight storage, desiccant, dry scoop, and smaller batches.");
    else
        copy_text(card.humidity_warning, sizeof(card.humidity_warning), "Humidity risk is moderate/low; keep lid closed between uses.");

    if (card.risks.segregation >= 0.55)
        copy_text(card.decanting_advice, sizeof(card.decanting_advice), "Decant gently in layers and stir/roll before dispensing to recombine fines and large pieces.");
    else if (card.risks.spill_avalanche >= 0.55)
        copy_text(card.decanting_advice, sizeof(card.decanting_advice), "Decant in two passes or use a tray lip/pour limiter to prevent avalanches.");
    else
        copy_text(card.decanting_advice, sizeof(card.decanting_advice), "Decant normally; avoid compacting by heavy tapping.");
    return card;
}

int granula_markdown_report(const GranulaFlowCard *card, char *buffer, size_t buffer_size) {
    if (!card || !buffer || buffer_size == 0) return -1;
    return snprintf(buffer, buffer_size,
        "# Granula Pantry Flow Card: %s in %s\n\n"
        "- Flow class: **%s**\n"
        "- Angle of repose: %.1f deg\n"
        "- Fill ratio/headspace: %.0f%% / %.1f cm\n"
        "- Mouth-to-particle ratio: %.1f\n"
        "- Scoop clearance: %.1f cm\n\n"
        "## Risk scores\n"
        "- Jamming/arching: %.2f (%s)\n"
        "- Ratholing/FIFO failure: %.2f (%s)\n"
        "- Caking: %.2f (%s)\n"
        "- Segregation: %.2f (%s)\n"
        "- Spill/avalanche: %.2f (%s)\n"
        "- Stale-zone: %.2f (%s)\n\n"
        "## Recommendations\n"
        "- Container: %s\n"
        "- Fill line: %s\n"
        "- Scoop: %s\n"
        "- Rotation: %s\n"
        "- Humidity: %s\n"
        "- Decanting: %s\n",
        card->material.name, card->container.name,
        granula_flow_class_name(card->flow_class),
        granula_angle_of_repose(&card->material),
        card->analysis.fill_ratio * 100.0, card->analysis.headspace_cm,
        card->analysis.mouth_ratio, card->analysis.scoop_clearance_cm,
        card->risks.jamming_arching, granula_risk_level_name(granula_risk_level(card->risks.jamming_arching)),
        card->risks.rathole_fifo, granula_risk_level_name(granula_risk_level(card->risks.rathole_fifo)),
        card->risks.caking, granula_risk_level_name(granula_risk_level(card->risks.caking)),
        card->risks.segregation, granula_risk_level_name(granula_risk_level(card->risks.segregation)),
        card->risks.spill_avalanche, granula_risk_level_name(granula_risk_level(card->risks.spill_avalanche)),
        card->risks.stale_zone, granula_risk_level_name(granula_risk_level(card->risks.stale_zone)),
        card->container_choice, card->fill_line, card->scoop_strategy,
        card->rotation_ritual, card->humidity_warning, card->decanting_advice);
}
