#pragma once

extern bool  g_esp, g_esp_box, g_esp_health, g_esp_name, g_esp_line, g_esp_dist;
extern bool  g_aim;
extern float g_aim_fov, g_aim_smooth;
extern bool  g_running;

void config_save();
void config_load();
