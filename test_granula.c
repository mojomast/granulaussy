#include "greatest.h"
#include "granula.h"
#include <string.h>

TEST material_defaults_distinguish_powder_and_beans(void) {
    GranulaMaterial flour = granula_material("flour", GRANULA_PARTICLE_POWDER, 0.02, 0.2);
    GranulaMaterial beans = granula_material("beans", GRANULA_PARTICLE_BEAN, 8.0, 14.0);
    ASSERT(flour.humidity_affinity > beans.humidity_affinity);
    ASSERT(flour.cohesion > beans.cohesion);
    ASSERT(granula_angle_of_repose(&flour) > granula_angle_of_repose(&beans));
    PASS();
}

TEST wide_low_rice_bin_is_low_jam_risk(void) {
    GranulaMaterial rice = granula_material("rice", GRANULA_PARTICLE_GRANULE, 1.5, 6.0);
    GranulaContainer bin = granula_container("wide bin", 18.0, 28.0, 22.0, 24.0, 12.0);
    bin.wall_friction = GRANULA_WALL_SMOOTH;
    GranulaFlowCard card = granula_evaluate(&rice, &bin);
    ASSERT(card.risks.jamming_arching < 0.35);
    ASSERT(card.risks.spill_avalanche < 0.45);
    ASSERT(card.analysis.headspace_cm > 5.0);
    PASS();
}

TEST narrow_spout_flags_large_kibble_jamming(void) {
    GranulaMaterial kibble = granula_material("dog kibble", GRANULA_PARTICLE_PELLET, 7.0, 18.0);
    kibble.size_spread = 0.65;
    GranulaContainer dispenser = granula_container("narrow dispenser", 36.0, 18.0, 18.0, 3.5, 30.0);
    dispenser.access_mode = GRANULA_ACCESS_DISPENSE;
    GranulaFlowCard card = granula_evaluate(&kibble, &dispenser);
    ASSERT(card.risks.jamming_arching > 0.55);
    ASSERT_EQ(GRANULA_FLOW_JAM_PRONE, card.flow_class);
    PASS();
}

TEST tall_rough_powder_container_flags_rathole_and_stale_zone(void) {
    GranulaMaterial powder = granula_material("laundry powder", GRANULA_PARTICLE_POWDER, 0.1, 1.5);
    GranulaContainer tub = granula_container("deep rough tub", 42.0, 12.0, 12.0, 11.0, 38.0);
    tub.wall_friction = GRANULA_WALL_ROUGH;
    tub.access_mode = GRANULA_ACCESS_SCOOP;
    GranulaFlowCard card = granula_evaluate(&powder, &tub);
    ASSERT(card.risks.rathole_fifo > 0.65);
    ASSERT(card.risks.stale_zone > 0.65);
    ASSERT(strstr(card.rotation_ritual, "stir") != 0 || strstr(card.rotation_ritual, "empty") != 0);
    PASS();
}

TEST hygroscopic_flour_produces_caking_warning(void) {
    GranulaMaterial flour = granula_material("flour", GRANULA_PARTICLE_POWDER, 0.02, 0.2);
    flour.humidity_affinity = 0.95;
    flour.cohesion = 0.80;
    GranulaContainer jar = granula_container("jar", 24.0, 16.0, 16.0, 14.0, 18.0);
    GranulaFlowCard card = granula_evaluate(&flour, &jar);
    ASSERT(card.risks.caking > 0.65);
    ASSERT(strstr(card.humidity_warning, "desiccant") != 0);
    PASS();
}

TEST cereal_near_full_pour_container_flags_avalanche(void) {
    GranulaMaterial cereal = granula_material("cornflakes", GRANULA_PARTICLE_FLAKE, 8.0, 25.0);
    GranulaContainer box = granula_container("cereal box", 30.0, 18.0, 8.0, 7.0, 29.0);
    box.access_mode = GRANULA_ACCESS_POUR;
    box.has_tray_lip = 0;
    GranulaFlowCard card = granula_evaluate(&cereal, &box);
    ASSERT(card.risks.spill_avalanche > 0.65);
    ASSERT(card.recommended_fill_ratio < 0.75);
    PASS();
}

TEST irregular_birdseed_flags_segregation_and_decanting_advice(void) {
    GranulaMaterial seed = granula_material("birdseed", GRANULA_PARTICLE_IRREGULAR_MIX, 0.8, 9.0);
    seed.size_spread = 0.95;
    seed.dust_fraction = 0.45;
    GranulaContainer jar = granula_container("seed jar", 26.0, 17.0, 17.0, 15.0, 20.0);
    jar.access_mode = GRANULA_ACCESS_POUR;
    GranulaFlowCard card = granula_evaluate(&seed, &jar);
    ASSERT(card.risks.segregation > 0.70);
    ASSERT(strstr(card.decanting_advice, "stir") != 0 || strstr(card.decanting_advice, "fines") != 0);
    PASS();
}

TEST scoop_clearance_warning_for_tight_mouth(void) {
    GranulaMaterial sugar = granula_material("sugar", GRANULA_PARTICLE_GRANULE, 0.4, 1.0);
    GranulaContainer jar = granula_container("tight jar", 20.0, 12.0, 12.0, 7.0, 12.0);
    jar.scoop_width_cm = 10.0;
    jar.scoop_depth_cm = 13.0;
    GranulaFlowCard card = granula_evaluate(&sugar, &jar);
    ASSERT(card.analysis.scoop_clearance_cm < 0.0);
    ASSERT(strstr(card.scoop_strategy, "narrower scoop") != 0);
    PASS();
}

TEST shelf_cascade_reduced_by_tray_lip(void) {
    GranulaMaterial rice = granula_material("rice", GRANULA_PARTICLE_GRANULE, 1.5, 6.0);
    GranulaContainer high = granula_container("high shelf", 25.0, 20.0, 20.0, 18.0, 24.0);
    high.shelf_height_cm = 180.0;
    high.shelf_load_kg = 7.0;
    high.stacked_or_tilted = 1;
    high.has_tray_lip = 0;
    GranulaContainer tray = high;
    tray.has_tray_lip = 1;
    GranulaContainerAnalysis a = granula_analyze_container(&rice, &high);
    GranulaContainerAnalysis b = granula_analyze_container(&rice, &tray);
    ASSERT(a.shelf_cascade_risk > b.shelf_cascade_risk);
    ASSERT(a.shelf_cascade_risk > 0.60);
    PASS();
}

TEST markdown_report_contains_flow_card_sections(void) {
    GranulaMaterial coffee = granula_material("coffee beans", GRANULA_PARTICLE_BEAN, 6.0, 12.0);
    GranulaContainer can = granula_container("coffee canister", 18.0, 14.0, 14.0, 12.0, 12.0);
    GranulaFlowCard card = granula_evaluate(&coffee, &can);
    char report[4096];
    int n = granula_markdown_report(&card, report, sizeof(report));
    ASSERT(n > 0);
    ASSERT(strstr(report, "Granula Pantry Flow Card") != 0);
    ASSERT(strstr(report, "Risk scores") != 0);
    ASSERT(strstr(report, "Recommendations") != 0);
    ASSERT(strstr(report, "coffee beans") != 0);
    PASS();
}

SUITE(granula_suite) {
    RUN_TEST(material_defaults_distinguish_powder_and_beans);
    RUN_TEST(wide_low_rice_bin_is_low_jam_risk);
    RUN_TEST(narrow_spout_flags_large_kibble_jamming);
    RUN_TEST(tall_rough_powder_container_flags_rathole_and_stale_zone);
    RUN_TEST(hygroscopic_flour_produces_caking_warning);
    RUN_TEST(cereal_near_full_pour_container_flags_avalanche);
    RUN_TEST(irregular_birdseed_flags_segregation_and_decanting_advice);
    RUN_TEST(scoop_clearance_warning_for_tight_mouth);
    RUN_TEST(shelf_cascade_reduced_by_tray_lip);
    RUN_TEST(markdown_report_contains_flow_card_sections);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(granula_suite);
    GREATEST_MAIN_END();
}
