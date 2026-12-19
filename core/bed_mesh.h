#pragma once
// Mesh bed leveling module (step 14.3). No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint8_t kMeshMaxPointsX = 5U;
constexpr uint8_t kMeshMaxPointsY = 5U;

static_assert((MC_MESH_POINTS_X >= 2U) && (MC_MESH_POINTS_X <= kMeshMaxPointsX), "MC_MESH_POINTS_X must be between 2 and kMeshMaxPointsX");
static_assert((MC_MESH_POINTS_Y >= 2U) && (MC_MESH_POINTS_Y <= kMeshMaxPointsY), "MC_MESH_POINTS_Y must be between 2 and kMeshMaxPointsY");

void    mc_mesh_init();
bool    mc_mesh_area_get(float& px_min, float& px_max, float& py_min, float& py_max);
bool    mc_mesh_grid_fits_area(uint8_t* bad_index = nullptr, float* bad_x_nozzle = nullptr, float* bad_y_nozzle = nullptr);
bool    mc_mesh_valid_get();
bool    mc_mesh_enabled_get();
void    mc_mesh_enabled_set(bool enable);
float   mc_mesh_fade_get();
bool    mc_mesh_fade_set(float fade_mm);
uint8_t mc_mesh_nx_get();
uint8_t mc_mesh_ny_get();
int32_t mc_mesh_point_get_um(uint8_t ix, uint8_t iy);
void    mc_mesh_point_set_um(uint8_t ix, uint8_t iy, int32_t corr_um);
void    mc_mesh_grid_clear();
void    mc_mesh_grid_commit_valid();
float   mc_mesh_interpolate(float x_nozzle, float y_nozzle);
void    mc_mesh_poll();

}  // namespace mc
