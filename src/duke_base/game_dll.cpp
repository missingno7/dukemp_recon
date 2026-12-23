// duke_base.dll: registration of the entity classes, then registration of the module in the host. One source file in the original (its inline functions 0xe03a0 stand behind
// the interface tables). File name: ours.
// Order of the interfaces: variables without initializer stand in .bss by a hash of their names, and of two names with the same hash the later declared one comes first. All 132
// such pairs of the original (0x183a2c..0x18423c) agree with this order.
#include "p3/if_script.h"
#include "p3/if_cmd.h"
#include "p3/if_lcl.h"
#include "p3/if_sys.h"
#include "p3/if_ci.h"
#include "p3/if_cdl.h"
#include "p3/if_process.h"
#include "p3/if_core.h"
#include "p3/if_pmd.h"
#include "p3/if_hw.h"
#include "p3/if_psm.h"
#include "p3/if_vfs.h"
#include "p3/if_message.h"
#include "p3/if_cvar.h"
#include "p3/if_mm.h"
#include "p3/if_inp.h"
#include "p3/if_ui.h"
#include "p3/if_snd.h"
#include "p3/if_phys.h"
#include "p3/if_pml.h"
#include "p3/if_client.h"
#include "p3/if_ent.h"
#include "p3/if_rend.h"
#include "p3/if_srv.h"
#include "p3/if_snd2.h"
#include "p3/if_prog.h"
#include "p3/if_impulse.h"
#include "p3/if_wm.h"
#include "p3/if_material.h"
#include "p3/if_tmr.h"
#include "p3/if_spawn.h"
#include "p3/if_skmod.h"
#include "p3/if_decal.h"
#include "p3/if_bind.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/game.h"
#include "p3/p3_process.h"
#include "game/gen/game_module_t.h"
#include "game/gen/activated_item_e.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_forcefield_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/actor_groundfire_e.h"
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/actor_model_e.h"
#include "game/gen/actor_mover_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_base_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/actor_proj_explo_e.h"
#include "game/gen/actor_proj_fm_bolt2_e.h"
#include "game/gen/actor_proj_fm_bolt_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/actor_proj_gray_e.h"
#include "game/gen/actor_proj_homing_fragment_e.h"
#include "game/gen/actor_proj_homing_grenade_e.h"
#include "game/gen/actor_proj_hover_grenade_e.h"
#include "game/gen/actor_proj_incend_grenade_e.h"
#include "game/gen/actor_proj_laser_bolt_e.h"
#include "game/gen/actor_proj_mduke_r_e.h"
#include "game/gen/actor_proj_mduke_ray_e.h"
#include "game/gen/actor_proj_mduke_torp_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/actor_proj_pc_rocket_e.h"
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/actor_proj_prpg_e.h"
#include "game/gen/actor_proj_qr_acid_e.h"
#include "game/gen/actor_proj_qr_barrel_e.h"
#include "game/gen/actor_proj_smech_r_e.h"
#include "game/gen/actor_teleffect_e.h"
#include "game/gen/actor_weap_arifle_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_geagle_e.h"
#include "game/gen/actor_weap_gray_e.h"
#include "game/gen/actor_weap_pbomb_e.h"
#include "game/gen/actor_weap_pcannon_e.h"
#include "game/gen/actor_weap_prpg_e.h"
#include "game/gen/actor_weap_shotgun_e.h"
#include "game/gen/actor_weap_x3000_e.h"
#include "game/gen/ammo_e.h"
#include "game/gen/area_cold_e.h"
#include "game/gen/area_damage_e.h"
#include "game/gen/area_flashlight_e.h"
#include "game/gen/area_force_e.h"
#include "game/gen/area_funk_e.h"
#include "game/gen/area_hide_e.h"
#include "game/gen/area_ice_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/area_mutate_e.h"
#include "game/gen/area_rain_e.h"
#include "game/gen/area_resist_e.h"
#include "game/gen/area_secret_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/area_waypoint_e.h"
#include "game/gen/arrow_e.h"
#include "game/gen/babe_e.h"
#include "game/gen/barrel_e.h"
#include "game/gen/blocker_e.h"
#include "game/gen/bobber_e.h"
#include "game/gen/boss_mechnukem_e.h"
#include "game/gen/boss_mechnukem_head_e.h"
#include "game/gen/boss_porkchopper_child_e.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/boss_queenroach_e.h"
#include "game/gen/boss_wozma_e.h"
#include "game/gen/breakable_adv_e.h"
#include "game/gen/breakable_obstacle_e.h"
#include "game/gen/camera_effect_explosion_e.h"
#include "game/gen/camera_quake_e.h"
#include "game/gen/cmp_set_e.h"
#include "game/gen/command_e.h"
#include "game/gen/crate_e.h"
#include "game/gen/credits_e.h"
#include "game/gen/cvar_e.h"
#include "game/gen/ego_e.h"
#include "game/gen/end_part_e.h"
#include "game/gen/explo_effect1_e.h"
#include "game/gen/fade_to_black_e.h"
#include "game/gen/fader_entity_e.h"
#include "game/gen/firework_e.h"
#include "game/gen/firework_spawner_e.h"
#include "game/gen/flashlight_e.h"
#include "game/gen/force_field_e.h"
#include "game/gen/forcefield_e.h"
#include "game/gen/game_track_auto_e.h"
#include "game/gen/game_track_e.h"
#include "game/gen/gun_e.h"
#include "game/gen/hdl_console_e.h"
#include "game/gen/help_area_e.h"
#include "game/gen/jet_exhaust_e.h"
#include "game/gen/jetpack_e.h"
#include "game/gen/juke_box_e_16add0.h"
#include "game/gen/key_e.h"
#include "game/gen/key_hole_e.h"
#include "game/gen/laser_e.h"
#include "game/gen/launcher_entity_e.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/life_e.h"
#include "game/gen/map_change_e.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/mechnukem_crane_e.h"
#include "game/gen/model_e.h"
#include "game/gen/monkey_bar_e.h"
#include "game/gen/monst_femech1_e.h"
#include "game/gen/monst_femech2_e.h"
#include "game/gen/monst_femech3_e.h"
#include "game/gen/monst_femechB_e.h"
#include "game/gen/monst_fly_e.h"
#include "game/gen/monst_gator_e.h"
#include "game/gen/monst_gatoroid1_e.h"
#include "game/gen/monst_gatoroid2_e.h"
#include "game/gen/monst_gatoroid3_e.h"
#include "game/gen/monst_gatoroidB_e.h"
#include "game/gen/monst_gloppoid1_e.h"
#include "game/gen/monst_gloppoid2_e.h"
#include "game/gen/monst_gloppoid3_e.h"
#include "game/gen/monst_gloppoidB_e.h"
#include "game/gen/monst_hovermech1_e.h"
#include "game/gen/monst_hovermech2_e.h"
#include "game/gen/monst_hovermech3_e.h"
#include "game/gen/monst_pig_e.h"
#include "game/gen/monst_pigoid1_e.h"
#include "game/gen/monst_pigoid2_e.h"
#include "game/gen/monst_pigoid3_e.h"
#include "game/gen/monst_rat_e.h"
#include "game/gen/monst_ratoid1_e.h"
#include "game/gen/monst_ratoid2_e.h"
#include "game/gen/monst_ratoid3_e.h"
#include "game/gen/monst_ratoidB_e.h"
#include "game/gen/monst_roach_e.h"
#include "game/gen/monst_roachoid1_e.h"
#include "game/gen/monst_roachoid2_e.h"
#include "game/gen/monst_roachoid3_e.h"
#include "game/gen/monst_roachoidB_e.h"
#include "game/gen/monst_securitymech1_e.h"
#include "game/gen/monst_securitymech2_e.h"
#include "game/gen/monst_securitymech3_e.h"
#include "game/gen/monst_talker_mgr_e.h"
#include "game/gen/mover_adv_e.h"
#include "game/gen/mover_elect_e.h"
#include "game/gen/mover_sub_e.h"
#include "game/gen/mover_sub_train_car_e.h"
#include "game/gen/nuke_e.h"
#include "game/gen/obstacle_e.h"
#include "game/gen/obstacle_mgr_e.h"
#include "game/gen/particle_damage_e.h"
#include "game/gen/particle_debris_e.h"
#include "game/gen/particle_dust_gen_e.h"
#include "game/gen/particle_jetwash_e.h"
#include "game/gen/particle_rain_e.h"
#include "game/gen/particles_e_140a98.h"
#include "game/gen/plainsound_e.h"
#include "game/gen/platform_entity_e.h"
#include "game/gen/player_give_e.h"
#include "game/gen/player_start_e.h"
#include "game/gen/player_take_e.h"
#include "game/gen/punch_flash_e.h"
#include "game/gen/roach_pod_e.h"
#include "game/gen/rope_e.h"
#include "game/gen/script_entity_e.h"
#include "game/gen/security_camera_e.h"
#include "game/gen/seesaw_e.h"
#include "game/gen/signaler_e.h"
#include "game/gen/spawner_entity_e.h"
#include "game/gen/sprite_explosion_e.h"
#include "game/gen/stairs_e.h"
#include "game/gen/timer_script_e.h"
#include "game/gen/trigger_porkchopper_e.h"
#include "game/gen/trigger_queenroach_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_button_group_e.h"
#include "game/gen/ui_fade_image_e.h"
#include "game/gen/ui_fade_text_e.h"
#include "game/gen/ui_frame_e.h"
#include "game/gen/ui_group_e.h"
#include "game/gen/ui_handler_default_e.h"
#include "game/gen/ui_hdl_black_e.h"
#include "game/gen/ui_hdl_credits_e.h"
#include "game/gen/ui_hdl_delete_game_e.h"
#include "game/gen/ui_hdl_episode_e.h"
#include "game/gen/ui_hdl_help_e.h"
#include "game/gen/ui_hdl_hud_e.h"
#include "game/gen/ui_hdl_intro_e.h"
#include "game/gen/ui_hdl_letterbox_e.h"
#include "game/gen/ui_hdl_loadgame_e.h"
#include "game/gen/ui_hdl_mainmenu_e.h"
#include "game/gen/ui_hdl_msgbox_e.h"
#include "game/gen/ui_hdl_newgame_e.h"
#include "game/gen/ui_hdl_nuke_e.h"
#include "game/gen/ui_hdl_options_controls_e.h"
#include "game/gen/ui_hdl_options_game_e.h"
#include "game/gen/ui_hdl_options_graphics_e.h"
#include "game/gen/ui_hdl_part_end_e.h"
#include "game/gen/ui_hdl_quit_e.h"
#include "game/gen/ui_hdl_security_cam_e.h"
#include "game/gen/ui_hdl_shortcuts_e.h"
#include "game/gen/ui_historyline_e.h"
#include "game/gen/ui_input_alphanum_e.h"
#include "game/gen/ui_inputline_e.h"
#include "game/gen/ui_light_e.h"
#include "game/gen/ui_logview_e.h"
#include "game/gen/ui_menuitem_e.h"
#include "game/gen/ui_model_e.h"
#include "game/gen/ui_modelview_e.h"
#include "game/gen/ui_slider_e.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_view_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/utility_track_e.h"
#include "game/gen/voice_over_e.h"
#include "game/gen/water_e.h"
#include "game/gen/wave_effector_e.h"
#include <windows.h>
#include "game/module_process.h"
#include "p3/if_process.h"
#include "p3/p3_math.h"
#include "p3/p3_image.h"

typedef entity_base_t *(*entity_factory_t)(const char *);
P3_IF(void, script_register, (const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_factory_t), void (*)(entity_base_t *), entity_factory_t));

void set_process_lock(void (*lock)(), void (*unlock)());
void register_assets();
void lock_process();
void unlock_process();

static entity_base_t *new_map_settings_e(const char *);
static entity_base_t *new_monkey_bar_e(const char *);
static entity_base_t *new_spawner_entity_e(const char *);
static entity_base_t *new_script_entity_e(const char *);
static entity_base_t *new_lens_flare_e(const char *);
static entity_base_t *new_fade_to_black_e(const char *);
static entity_base_t *new_utility_track_e(const char *);
static entity_base_t *new_trigger_porkchopper_e(const char *);
static entity_base_t *new_trigger_queenroach_e(const char *);
static entity_base_t *new_arrow_e(const char *);
static entity_base_t *new_launcher_entity_e(const char *);
static entity_base_t *new_rope_e(const char *);
static entity_base_t *new_end_part_e(const char *);
static entity_base_t *new_player_give_e(const char *);
static entity_base_t *new_player_take_e(const char *);
static entity_base_t *new_credits_e(const char *);
static entity_base_t *new_timer_script_e(const char *);
static entity_base_t *new_signaler_e(const char *);
static entity_base_t *new_cmp_set_e(const char *);
static entity_base_t *new_command_e(const char *);
static entity_base_t *new_cvar_e(const char *);
static entity_base_t *new_platform_entity_e(const char *);
static entity_base_t *new_mover_adv_e(const char *);
static entity_base_t *new_mover_sub_e(const char *);
static entity_base_t *new_mover_sub_train_car_e(const char *);
static entity_base_t *new_breakable_adv_e(const char *);
static entity_base_t *new_stairs_e(const char *);
static entity_base_t *new_seesaw_e(const char *);
static entity_base_t *new_force_field_e(const char *);
static entity_base_t *new_water_e(const char *);
static entity_base_t *new_wave_effector_e(const char *);
static entity_base_t *new_bobber_e(const char *);
static entity_base_t *new_blocker_e(const char *);
static entity_base_t *new_fader_entity_e(const char *);
static entity_base_t *new_mover_elect_e(const char *);
static entity_base_t *new_breakable_obstacle_e(const char *);
static entity_base_t *new_player_start_e(const char *);
static entity_base_t *new_juke_box_e_16add0(const char *);
static entity_base_t *new_plainsound_e(const char *);
static entity_base_t *new_particles_e_140a98(const char *);
static entity_base_t *new_actor_model_e(const char *);
static entity_base_t *new_model_e(const char *);
static entity_base_t *new_barrel_e(const char *);
static entity_base_t *new_crate_e(const char *);
static entity_base_t *new_activated_item_e(const char *);
static entity_base_t *new_key_hole_e(const char *);
static entity_base_t *new_babe_e(const char *);
static entity_base_t *new_obstacle_e(const char *);
static entity_base_t *new_obstacle_mgr_e(const char *);
static entity_base_t *new_firework_spawner_e(const char *);
static entity_base_t *new_laser_e(const char *);
static entity_base_t *new_roach_pod_e(const char *);
static entity_base_t *new_nuke_e(const char *);
static entity_base_t *new_ammo_e(const char *);
static entity_base_t *new_life_e(const char *);
static entity_base_t *new_key_e(const char *);
static entity_base_t *new_jetpack_e(const char *);
static entity_base_t *new_gun_e(const char *);
static entity_base_t *new_forcefield_e(const char *);
static entity_base_t *new_ego_e(const char *);
static entity_base_t *new_actor_explo_e(const char *);
static entity_base_t *new_camera_quake_e(const char *);
static entity_base_t *new_camera_effect_explosion_e(const char *);
static entity_base_t *new_actor_debris_e(const char *);
static entity_base_t *new_actor_gibs_e(const char *);
static entity_base_t *new_actor_teleffect_e(const char *);
static entity_base_t *new_actor_forcefield_e(const char *);
static entity_base_t *new_explo_effect1_e(const char *);
static entity_base_t *new_punch_flash_e(const char *);
static entity_base_t *new_security_camera_e(const char *);
static entity_base_t *new_voice_over_e(const char *);
static entity_base_t *new_monst_rat_e(const char *);
static entity_base_t *new_monst_pig_e(const char *);
static entity_base_t *new_monst_fly_e(const char *);
static entity_base_t *new_monst_gator_e(const char *);
static entity_base_t *new_monst_roach_e(const char *);
static entity_base_t *new_monst_pigoid1_e(const char *);
static entity_base_t *new_monst_pigoid2_e(const char *);
static entity_base_t *new_monst_pigoid3_e(const char *);
static entity_base_t *new_monst_femech1_e(const char *);
static entity_base_t *new_monst_femech2_e(const char *);
static entity_base_t *new_monst_femech3_e(const char *);
static entity_base_t *new_monst_femechB_e(const char *);
static entity_base_t *new_monst_hovermech1_e(const char *);
static entity_base_t *new_monst_hovermech2_e(const char *);
static entity_base_t *new_monst_hovermech3_e(const char *);
static entity_base_t *new_monst_gatoroid1_e(const char *);
static entity_base_t *new_monst_gatoroid2_e(const char *);
static entity_base_t *new_monst_gatoroid3_e(const char *);
static entity_base_t *new_monst_gatoroidB_e(const char *);
static entity_base_t *new_monst_ratoid1_e(const char *);
static entity_base_t *new_monst_ratoid2_e(const char *);
static entity_base_t *new_monst_ratoid3_e(const char *);
static entity_base_t *new_monst_ratoidB_e(const char *);
static entity_base_t *new_monst_roachoid1_e(const char *);
static entity_base_t *new_monst_roachoid2_e(const char *);
static entity_base_t *new_monst_roachoid3_e(const char *);
static entity_base_t *new_monst_roachoidB_e(const char *);
static entity_base_t *new_monst_gloppoid1_e(const char *);
static entity_base_t *new_monst_gloppoid2_e(const char *);
static entity_base_t *new_monst_gloppoid3_e(const char *);
static entity_base_t *new_monst_gloppoidB_e(const char *);
static entity_base_t *new_monst_securitymech1_e(const char *);
static entity_base_t *new_monst_securitymech2_e(const char *);
static entity_base_t *new_monst_securitymech3_e(const char *);
static entity_base_t *new_boss_porkchopper_e(const char *);
static entity_base_t *new_boss_porkchopper_child_e(const char *);
static entity_base_t *new_boss_queenroach_e(const char *);
static entity_base_t *new_boss_mechnukem_e(const char *);
static entity_base_t *new_boss_mechnukem_head_e(const char *);
static entity_base_t *new_mechnukem_crane_e(const char *);
static entity_base_t *new_boss_wozma_e(const char *);
static entity_base_t *new_monst_talker_mgr_e(const char *);
static entity_base_t *new_game_track_e(const char *);
static entity_base_t *new_game_track_auto_e(const char *);
static entity_base_t *new_area_switch_e(const char *);
static entity_base_t *new_area_ladder_e(const char *);
static entity_base_t *new_area_damage_e(const char *);
static entity_base_t *new_area_hide_e(const char *);
static entity_base_t *new_area_cold_e(const char *);
static entity_base_t *new_area_force_e(const char *);
static entity_base_t *new_area_ice_e(const char *);
static entity_base_t *new_area_resist_e(const char *);
static entity_base_t *new_area_flashlight_e(const char *);
static entity_base_t *new_area_funk_e(const char *);
static entity_base_t *new_help_area_e(const char *);
static entity_base_t *new_area_secret_e(const char *);
static entity_base_t *new_area_mutate_e(const char *);
static entity_base_t *new_map_change_e(const char *);
static entity_base_t *new_area_waypoint_e(const char *);
static entity_base_t *new_area_teleport_e(const char *);
static entity_base_t *new_area_rain_e(const char *);
static entity_base_t *new_actor_camera_e(const char *);
static entity_base_t *new_actor_player_e(const char *);
static entity_base_t *new_flashlight_e(const char *);
static entity_base_t *new_actor_mover_e(const char *);
static entity_base_t *new_firework_e(const char *);
static entity_base_t *new_actor_jetpack_e(const char *);
static entity_base_t *new_jet_exhaust_e(const char *);
static entity_base_t *new_actor_proj_base_e(const char *);
static entity_base_t *new_actor_proj_plasma_e(const char *);
static entity_base_t *new_actor_proj_pbomb_e(const char *);
static entity_base_t *new_actor_proj_pc_rocket_e(const char *);
static entity_base_t *new_actor_proj_qr_barrel_e(const char *);
static entity_base_t *new_actor_proj_qr_acid_e(const char *);
static entity_base_t *new_actor_proj_bullet_e(const char *);
static entity_base_t *new_actor_proj_laser_bolt_e(const char *);
static entity_base_t *new_actor_proj_glopp_e(const char *);
static entity_base_t *new_actor_proj_gray_e(const char *);
static entity_base_t *new_actor_proj_explo_e(const char *);
static entity_base_t *new_actor_proj_fm_bolt_e(const char *);
static entity_base_t *new_actor_proj_fm_bolt2_e(const char *);
static entity_base_t *new_actor_proj_prpg_e(const char *);
static entity_base_t *new_actor_proj_incend_grenade_e(const char *);
static entity_base_t *new_actor_proj_hover_grenade_e(const char *);
static entity_base_t *new_actor_proj_homing_grenade_e(const char *);
static entity_base_t *new_actor_proj_homing_fragment_e(const char *);
static entity_base_t *new_actor_proj_mduke_r_e(const char *);
static entity_base_t *new_actor_proj_mduke_torp_e(const char *);
static entity_base_t *new_actor_proj_mduke_ray_e(const char *);
static entity_base_t *new_actor_proj_smech_r_e(const char *);
static entity_base_t *new_actor_weap_base_e(const char *);
static entity_base_t *new_actor_weap_geagle_e(const char *);
static entity_base_t *new_actor_weap_shotgun_e(const char *);
static entity_base_t *new_actor_weap_x3000_e(const char *);
static entity_base_t *new_actor_weap_arifle_e(const char *);
static entity_base_t *new_actor_weap_pbomb_e(const char *);
static entity_base_t *new_actor_weap_gray_e(const char *);
static entity_base_t *new_actor_weap_pcannon_e(const char *);
static entity_base_t *new_actor_weap_prpg_e(const char *);
static entity_base_t *new_particle_rain_e(const char *);
static entity_base_t *new_particle_debris_e(const char *);
static entity_base_t *new_particle_damage_e(const char *);
static entity_base_t *new_particle_dust_gen_e(const char *);
static entity_base_t *new_particle_jetwash_e(const char *);
static entity_base_t *new_sprite_explosion_e(const char *);
static entity_base_t *new_actor_groundfire_e(const char *);
static entity_base_t *new_ui_slider_e(const char *);
static entity_base_t *new_ui_historyline_e(const char *);
static entity_base_t *new_ui_inputline_e(const char *);
static entity_base_t *new_ui_logview_e(const char *);
static entity_base_t *new_ui_group_e(const char *);
static entity_base_t *new_ui_menuitem_e(const char *);
static entity_base_t *new_ui_modelview_e(const char *);
static entity_base_t *new_ui_window_e(const char *);
static entity_base_t *new_ui_text_e(const char *);
static entity_base_t *new_ui_button_e(const char *);
static entity_base_t *new_ui_frame_e(const char *);
static entity_base_t *new_ui_view_e(const char *);
static entity_base_t *new_hdl_console_e(const char *);
static entity_base_t *new_ui_handler_default_e(const char *);
static entity_base_t *new_ui_hdl_hud_e(const char *);
static entity_base_t *new_ui_hdl_mainmenu_e(const char *);
static entity_base_t *new_ui_hdl_newgame_e(const char *);
static entity_base_t *new_ui_hdl_loadgame_e(const char *);
static entity_base_t *new_ui_hdl_options_graphics_e(const char *);
static entity_base_t *new_ui_hdl_options_game_e(const char *);
static entity_base_t *new_ui_hdl_options_controls_e(const char *);
static entity_base_t *new_ui_hdl_episode_e(const char *);
static entity_base_t *new_ui_hdl_black_e(const char *);
static entity_base_t *new_ui_hdl_quit_e(const char *);
static entity_base_t *new_ui_model_e(const char *);
static entity_base_t *new_ui_fade_text_e(const char *);
static entity_base_t *new_ui_fade_image_e(const char *);
static entity_base_t *new_ui_button_group_e(const char *);
static entity_base_t *new_ui_hdl_nuke_e(const char *);
static entity_base_t *new_ui_light_e(const char *);
static entity_base_t *new_ui_hdl_letterbox_e(const char *);
static entity_base_t *new_ui_hdl_part_end_e(const char *);
static entity_base_t *new_ui_hdl_security_cam_e(const char *);
static entity_base_t *new_ui_hdl_credits_e(const char *);
static entity_base_t *new_ui_hdl_help_e(const char *);
static entity_base_t *new_ui_hdl_intro_e(const char *);
static entity_base_t *new_ui_input_alphanum_e(const char *);
static entity_base_t *new_ui_hdl_delete_game_e(const char *);
static entity_base_t *new_ui_hdl_shortcuts_e(const char *);
static entity_base_t *new_ui_hdl_msgbox_e(const char *);

void delete_entity(entity_base_t *e)
{
	if (game_module->process)
		game_module->process->unlock();
	if (e)
		delete e;
}

entity_base_t *create_entity(const char *name, entity_factory_t factory)
{
	vprocess_t *process = game_module->process;
	entity_base_t *e = factory(name);
	if (!e)
		error("%s: entity '%s' not found", "<duke_base>", name);
	else if (process)
		process->lock();
	return e;
}

void register_class(const char *name, const char *category, int flag0, int flag1, entity_factory_t factory)
{
	script_register(name, category, flag0, flag1, create_entity, delete_entity, factory);
}

extern const char *classname_activated_item;
extern const char *classname_actor_camera;
extern const char *classname_actor_debris;
extern const char *classname_actor_explo;
extern const char *classname_actor_forcefield;
extern const char *classname_actor_gibs;
extern const char *classname_actor_groundfire;
extern const char *classname_actor_jetpack;
extern const char *classname_actor_model;
extern const char *classname_actor_mover;
extern const char *classname_actor_player;
extern const char *classname_actor_proj_base;
extern const char *classname_actor_proj_bullet;
extern const char *classname_actor_proj_explo;
extern const char *classname_actor_proj_fm_bolt;
extern const char *classname_actor_proj_fm_bolt2;
extern const char *classname_actor_proj_glopp;
extern const char *classname_actor_proj_gray;
extern const char *classname_actor_proj_homing_fragment;
extern const char *classname_actor_proj_homing_grenade;
extern const char *classname_actor_proj_hover_grenade;
extern const char *classname_actor_proj_incend_grenade;
extern const char *classname_actor_proj_laser_bolt;
extern const char *classname_actor_proj_mduke_r;
extern const char *classname_actor_proj_mduke_ray;
extern const char *classname_actor_proj_mduke_torp;
extern const char *classname_actor_proj_pbomb;
extern const char *classname_actor_proj_pc_rocket;
extern const char *classname_actor_proj_plasma;
extern const char *classname_actor_proj_prpg;
extern const char *classname_actor_proj_qr_acid;
extern const char *classname_actor_proj_qr_barrel;
extern const char *classname_actor_proj_smech_r;
extern const char *classname_actor_teleffect;
extern const char *classname_actor_weap_arifle;
extern const char *classname_actor_weap_base;
extern const char *classname_actor_weap_geagle;
extern const char *classname_actor_weap_gray;
extern const char *classname_actor_weap_pbomb;
extern const char *classname_actor_weap_pcannon;
extern const char *classname_actor_weap_prpg;
extern const char *classname_actor_weap_shotgun;
extern const char *classname_actor_weap_x3000;
extern const char *classname_ammo;
extern const char *classname_area_cold;
extern const char *classname_area_damage;
extern const char *classname_area_flashlight;
extern const char *classname_area_force;
extern const char *classname_area_funk;
extern const char *classname_area_hide;
extern const char *classname_area_ice;
extern const char *classname_area_ladder;
extern const char *classname_area_mutate;
extern const char *classname_area_resist;
extern const char *classname_area_secret;
extern const char *classname_area_switch;
extern const char *classname_area_teleport;
extern const char *classname_area_waypoint;
extern const char *classname_arrow;
extern const char *classname_babe;
extern const char *classname_barrel;
extern const char *classname_blocker;
extern const char *classname_bobber;
extern const char *classname_boss_mechnukem;
extern const char *classname_boss_mechnukem_head;
extern const char *classname_boss_porkchopper;
extern const char *classname_boss_porkchopper_child;
extern const char *classname_boss_queenroach;
extern const char *classname_boss_wozma;
extern const char *classname_breakable_adv;
extern const char *classname_breakable_obstacle;
extern const char *classname_camera_effect_explosion;
extern const char *classname_camera_quake;
extern const char *classname_cmp_set;
extern const char *classname_command;
extern const char *classname_crate;
extern const char *classname_credits;
extern const char *classname_cvar;
extern const char *classname_ego;
extern const char *classname_end_part;
extern const char *classname_explo_effect1;
extern const char *classname_fade_to_black;
extern const char *classname_fader_entity;
extern const char *classname_firework;
extern const char *classname_firework_spawner;
extern const char *classname_flashlight;
extern const char *classname_force_field;
extern const char *classname_forcefield;
extern const char *classname_game_track;
extern const char *classname_game_track_auto;
extern const char *classname_gun;
extern const char *classname_help_area;
extern const char *classname_jet_exhaust;
extern const char *classname_jetpack;
extern const char *classname_juke_box;
extern const char *classname_key;
extern const char *classname_key_hole;
extern const char *classname_laser;
extern const char *classname_launcher_entity;
extern const char *classname_lens_flare;
extern const char *classname_life;
extern const char *classname_map_change;
extern const char *classname_map_settings;
extern const char *classname_mechnukem_crane;
extern const char *classname_model;
extern const char *classname_monkey_bar;
extern const char *classname_monst_femech1;
extern const char *classname_monst_femech2;
extern const char *classname_monst_femech3;
extern const char *classname_monst_femechB;
extern const char *classname_monst_fly;
extern const char *classname_monst_gator;
extern const char *classname_monst_gatoroid1;
extern const char *classname_monst_gatoroid2;
extern const char *classname_monst_gatoroid3;
extern const char *classname_monst_gatoroidB;
extern const char *classname_monst_gloppoid1;
extern const char *classname_monst_gloppoid2;
extern const char *classname_monst_gloppoid3;
extern const char *classname_monst_gloppoidB;
extern const char *classname_monst_hovermech1;
extern const char *classname_monst_hovermech2;
extern const char *classname_monst_hovermech3;
extern const char *classname_monst_pig;
extern const char *classname_monst_pigoid1;
extern const char *classname_monst_pigoid2;
extern const char *classname_monst_pigoid3;
extern const char *classname_monst_rat;
extern const char *classname_monst_ratoid1;
extern const char *classname_monst_ratoid2;
extern const char *classname_monst_ratoid3;
extern const char *classname_monst_ratoidB;
extern const char *classname_monst_roach;
extern const char *classname_monst_roachoid1;
extern const char *classname_monst_roachoid2;
extern const char *classname_monst_roachoid3;
extern const char *classname_monst_roachoidB;
extern const char *classname_monst_securitymech1;
extern const char *classname_monst_securitymech2;
extern const char *classname_monst_securitymech3;
extern const char *classname_monst_talker_mgr;
extern const char *classname_mover_adv;
extern const char *classname_mover_elect;
extern const char *classname_mover_sub;
extern const char *classname_mover_sub_train_car;
extern const char *classname_nuke;
extern const char *classname_obstacle;
extern const char *classname_obstacle_mgr;
extern const char *classname_particle_damage;
extern const char *classname_particle_dust_gen;
extern const char *classname_particle_jetwash;
extern const char *classname_particles_2;
extern const char *classname_plainsound;
extern const char *classname_platform_entity;
extern const char *classname_player_give;
extern const char *classname_player_start;
extern const char *classname_player_take;
extern const char *classname_punch_flash;
extern const char *classname_roach_pod;
extern const char *classname_rope;
extern const char *classname_script_entity;
extern const char *classname_security_camera;
extern const char *classname_seesaw;
extern const char *classname_signaler;
extern const char *classname_spawner_entity;
extern const char *classname_sprite_explosion;
extern const char *classname_stairs;
extern const char *classname_timer_script;
extern const char *classname_trigger_porkchopper;
extern const char *classname_trigger_queenroach;
extern const char *classname_ui_handler_default;
extern const char *classname_utility_track;
extern const char *classname_voice_over;
extern const char *classname_water;
extern const char *classname_wave_effector;

void register_classes()
{
	set_process_lock(lock_process, unlock_process);
	register_assets();
	register_class(classname_map_settings, "utilities", 0, 1, new_map_settings_e);
	register_class(classname_monkey_bar, "utilities", 0, 1, new_monkey_bar_e);
	register_class(classname_spawner_entity, "utilities", 0, 1, new_spawner_entity_e);
	register_class(classname_script_entity, "utilities", 0, 1, new_script_entity_e);
	register_class(classname_lens_flare, "utilities", 0, 1, new_lens_flare_e);
	register_class(classname_fade_to_black, "utilities", 0, 1, new_fade_to_black_e);
	register_class(classname_utility_track, "utilities", 0, 1, new_utility_track_e);
	register_class(classname_trigger_porkchopper, "utilities", 0, 1, new_trigger_porkchopper_e);
	register_class(classname_trigger_queenroach, "utilities", 0, 1, new_trigger_queenroach_e);
	register_class(classname_arrow, "utilities", 0, 0, new_arrow_e);
	register_class(classname_launcher_entity, "utilities", 0, 1, new_launcher_entity_e);
	register_class(classname_rope, "utilities", 0, 1, new_rope_e);
	register_class(classname_end_part, "utilities", 0, 1, new_end_part_e);
	register_class(classname_player_give, "utilities", 0, 1, new_player_give_e);
	register_class(classname_player_take, "utilities", 0, 1, new_player_take_e);
	register_class(classname_credits, "utilities", 0, 1, new_credits_e);
	register_class(classname_timer_script, "logic", 0, 1, new_timer_script_e);
	register_class(classname_signaler, "logic", 0, 1, new_signaler_e);
	register_class(classname_cmp_set, "logic", 0, 1, new_cmp_set_e);
	register_class(classname_command, "logic", 0, 1, new_command_e);
	register_class(classname_cvar, "logic", 0, 1, new_cvar_e);
	register_class(classname_platform_entity, "world", 0, 1, new_platform_entity_e);
	register_class(classname_mover_adv, "world", 0, 1, new_mover_adv_e);
	register_class(classname_mover_sub, "world", 0, 1, new_mover_sub_e);
	register_class(classname_mover_sub_train_car, "world", 0, 1, new_mover_sub_train_car_e);
	register_class(classname_breakable_adv, "world", 0, 1, new_breakable_adv_e);
	register_class(classname_stairs, "world", 0, 1, new_stairs_e);
	register_class(classname_seesaw, "world", 0, 1, new_seesaw_e);
	register_class(classname_force_field, "world", 0, 1, new_force_field_e);
	register_class(classname_water, "world", 0, 1, new_water_e);
	register_class(classname_wave_effector, "world", 0, 1, new_wave_effector_e);
	register_class(classname_bobber, "world", 0, 1, new_bobber_e);
	register_class(classname_blocker, "world", 0, 1, new_blocker_e);
	register_class(classname_fader_entity, "world", 0, 1, new_fader_entity_e);
	register_class(classname_mover_elect, "world", 0, 1, new_mover_elect_e);
	register_class(classname_breakable_obstacle, "world", 0, 1, new_breakable_obstacle_e);
	register_class(classname_player_start, "spawnpoint.startpos", 0, 1, new_player_start_e);
	register_class(classname_juke_box, "sound", 0, 1, new_juke_box_e_16add0);
	register_class(classname_plainsound, "sound", 0, 1, new_plainsound_e);
	register_class(classname_particles_2, "object", 0, 1, new_particles_e_140a98);
	register_class(classname_actor_model, "object", 0, 0, new_actor_model_e);
	register_class(classname_model, "object", 0, 1, new_model_e);
	register_class(classname_barrel, "object", 0, 1, new_barrel_e);
	register_class(classname_crate, "object", 0, 1, new_crate_e);
	register_class(classname_activated_item, "object", 0, 1, new_activated_item_e);
	register_class(classname_key_hole, "object", 0, 1, new_key_hole_e);
	register_class(classname_babe, "object", 0, 1, new_babe_e);
	register_class(classname_obstacle, "object", 0, 1, new_obstacle_e);
	register_class(classname_obstacle_mgr, "object", 0, 1, new_obstacle_mgr_e);
	register_class(classname_firework_spawner, "object", 0, 1, new_firework_spawner_e);
	register_class(classname_laser, "object", 0, 1, new_laser_e);
	register_class(classname_roach_pod, "object", 0, 1, new_roach_pod_e);
	register_class(classname_nuke, "powerup", 0, 1, new_nuke_e);
	register_class(classname_ammo, "powerup", 0, 1, new_ammo_e);
	register_class(classname_life, "powerup", 0, 1, new_life_e);
	register_class(classname_key, "powerup", 0, 1, new_key_e);
	register_class(classname_jetpack, "powerup", 0, 1, new_jetpack_e);
	register_class(classname_gun, "powerup", 0, 1, new_gun_e);
	register_class(classname_forcefield, "powerup", 0, 1, new_forcefield_e);
	register_class(classname_ego, "powerup", 0, 1, new_ego_e);
	register_class(classname_actor_explo, "effect", 0, 1, new_actor_explo_e);
	register_class(classname_camera_quake, "effect", 0, 1, new_camera_quake_e);
	register_class(classname_camera_effect_explosion, "effect", 0, 0, new_camera_effect_explosion_e);
	register_class(classname_actor_debris, "effect", 0, 1, new_actor_debris_e);
	register_class(classname_actor_gibs, "effect", 0, 1, new_actor_gibs_e);
	register_class(classname_actor_teleffect, "effect", 0, 0, new_actor_teleffect_e);
	register_class(classname_actor_forcefield, "effect", 0, 0, new_actor_forcefield_e);
	register_class(classname_explo_effect1, "effect", 0, 0, new_explo_effect1_e);
	register_class(classname_punch_flash, "effect", 0, 0, new_punch_flash_e);
	register_class(classname_security_camera, "camera", 0, 1, new_security_camera_e);
	register_class(classname_voice_over, "sound", 0, 1, new_voice_over_e);
	register_class(classname_monst_rat, "monsters.e04", 0, 1, new_monst_rat_e);
	register_class(classname_monst_pig, "monsters.e01", 0, 1, new_monst_pig_e);
	register_class(classname_monst_fly, "monsters.e04", 0, 1, new_monst_fly_e);
	register_class(classname_monst_gator, "monsters.e04", 0, 1, new_monst_gator_e);
	register_class(classname_monst_roach, "monsters.e03", 0, 1, new_monst_roach_e);
	register_class(classname_monst_pigoid1, "monsters.e01", 0, 1, new_monst_pigoid1_e);
	register_class(classname_monst_pigoid2, "monsters.e01", 0, 1, new_monst_pigoid2_e);
	register_class(classname_monst_pigoid3, "monsters.e01", 0, 1, new_monst_pigoid3_e);
	register_class(classname_monst_femech1, "monsters.e01", 0, 1, new_monst_femech1_e);
	register_class(classname_monst_femech2, "monsters.e01", 0, 1, new_monst_femech2_e);
	register_class(classname_monst_femech3, "monsters.e01", 0, 1, new_monst_femech3_e);
	register_class(classname_monst_femechB, "monsters.e01", 0, 1, new_monst_femechB_e);
	register_class(classname_monst_hovermech1, "monsters.e01", 0, 1, new_monst_hovermech1_e);
	register_class(classname_monst_hovermech2, "monsters.e01", 0, 1, new_monst_hovermech2_e);
	register_class(classname_monst_hovermech3, "monsters.e01", 0, 1, new_monst_hovermech3_e);
	register_class(classname_monst_gatoroid1, "monsters.e02", 0, 1, new_monst_gatoroid1_e);
	register_class(classname_monst_gatoroid2, "monsters.e02", 0, 1, new_monst_gatoroid2_e);
	register_class(classname_monst_gatoroid3, "monsters.e02", 0, 1, new_monst_gatoroid3_e);
	register_class(classname_monst_gatoroidB, "monsters.e02", 0, 1, new_monst_gatoroidB_e);
	register_class(classname_monst_ratoid1, "monsters.e03", 0, 1, new_monst_ratoid1_e);
	register_class(classname_monst_ratoid2, "monsters.e03", 0, 1, new_monst_ratoid2_e);
	register_class(classname_monst_ratoid3, "monsters.e03", 0, 1, new_monst_ratoid3_e);
	register_class(classname_monst_ratoidB, "monsters.e03", 0, 1, new_monst_ratoidB_e);
	register_class(classname_monst_roachoid1, "monsters.e03", 0, 1, new_monst_roachoid1_e);
	register_class(classname_monst_roachoid2, "monsters.e03", 0, 1, new_monst_roachoid2_e);
	register_class(classname_monst_roachoid3, "monsters.e03", 0, 1, new_monst_roachoid3_e);
	register_class(classname_monst_roachoidB, "monsters.e03", 0, 1, new_monst_roachoidB_e);
	register_class(classname_monst_gloppoid1, "monsters.e04", 0, 1, new_monst_gloppoid1_e);
	register_class(classname_monst_gloppoid2, "monsters.e04", 0, 1, new_monst_gloppoid2_e);
	register_class(classname_monst_gloppoid3, "monsters.e04", 0, 1, new_monst_gloppoid3_e);
	register_class(classname_monst_gloppoidB, "monsters.e04", 0, 1, new_monst_gloppoidB_e);
	register_class(classname_monst_securitymech1, "monsters.e05", 0, 1, new_monst_securitymech1_e);
	register_class(classname_monst_securitymech2, "monsters.e05", 0, 1, new_monst_securitymech2_e);
	register_class(classname_monst_securitymech3, "monsters.e05", 0, 1, new_monst_securitymech3_e);
	register_class(classname_boss_porkchopper, "monsters.e01", 0, 1, new_boss_porkchopper_e);
	register_class(classname_boss_porkchopper_child, "monsters.e01", 0, 0, new_boss_porkchopper_child_e);
	register_class(classname_boss_queenroach, "monsters.e04", 0, 1, new_boss_queenroach_e);
	register_class(classname_boss_mechnukem, "monsters.e08", 0, 1, new_boss_mechnukem_e);
	register_class(classname_boss_mechnukem_head, "monsters.e08", 0, 1, new_boss_mechnukem_head_e);
	register_class(classname_mechnukem_crane, "monsters.e08", 0, 1, new_mechnukem_crane_e);
	register_class(classname_boss_wozma, "monsters.e08", 0, 1, new_boss_wozma_e);
	register_class(classname_monst_talker_mgr, "internals", 0, 0, new_monst_talker_mgr_e);
	register_class(classname_game_track, "areas.interactive", 0, 1, new_game_track_e);
	register_class(classname_game_track_auto, "areas.interactive", 0, 1, new_game_track_auto_e);
	register_class(classname_area_switch, "areas.interactive", 0, 1, new_area_switch_e);
	register_class(classname_area_ladder, "areas.interactive", 0, 1, new_area_ladder_e);
	register_class(classname_area_damage, "areas.effectors", 0, 1, new_area_damage_e);
	register_class(classname_area_hide, "areas.effectors", 0, 1, new_area_hide_e);
	register_class(classname_area_cold, "areas.effectors", 0, 1, new_area_cold_e);
	register_class(classname_area_force, "areas.effectors", 0, 1, new_area_force_e);
	register_class(classname_area_ice, "areas.effectors", 0, 1, new_area_ice_e);
	register_class(classname_area_resist, "areas.effectors", 0, 1, new_area_resist_e);
	register_class(classname_area_flashlight, "areas.effectors", 0, 1, new_area_flashlight_e);
	register_class(classname_area_funk, "areas.effectors", 0, 1, new_area_funk_e);
	register_class(classname_help_area, "areas.events", 0, 1, new_help_area_e);
	register_class(classname_area_secret, "areas.events", 0, 1, new_area_secret_e);
	register_class(classname_area_mutate, "areas.events", 0, 1, new_area_mutate_e);
	register_class(classname_map_change, "areas.events", 0, 1, new_map_change_e);
	register_class(classname_area_waypoint, "areas.events", 0, 1, new_area_waypoint_e);
	register_class(classname_area_teleport, "areas.events", 0, 1, new_area_teleport_e);
	register_class(classname_area_rain, "areas", 0, 1, new_area_rain_e);
	register_class(classname_actor_camera, "internal", 0, 0, new_actor_camera_e);
	register_class(classname_actor_player, "internal", 0, 0, new_actor_player_e);
	register_class(classname_flashlight, "internal", 0, 0, new_flashlight_e);
	register_class(classname_actor_mover, "internal", 0, 0, new_actor_mover_e);
	register_class(classname_firework, "internal", 0, 0, new_firework_e);
	register_class(classname_actor_jetpack, "internal", 0, 0, new_actor_jetpack_e);
	register_class(classname_jet_exhaust, "internal", 0, 0, new_jet_exhaust_e);
	register_class(classname_actor_proj_base, "internal", 0, 0, new_actor_proj_base_e);
	register_class(classname_actor_proj_plasma, "internal", 0, 0, new_actor_proj_plasma_e);
	register_class(classname_actor_proj_pbomb, "internal", 0, 0, new_actor_proj_pbomb_e);
	register_class(classname_actor_proj_pc_rocket, "internal", 0, 0, new_actor_proj_pc_rocket_e);
	register_class(classname_actor_proj_qr_barrel, "internal", 0, 0, new_actor_proj_qr_barrel_e);
	register_class(classname_actor_proj_qr_acid, "internal", 0, 0, new_actor_proj_qr_acid_e);
	register_class(classname_actor_proj_bullet, "internal", 0, 0, new_actor_proj_bullet_e);
	register_class(classname_actor_proj_laser_bolt, "internal", 0, 0, new_actor_proj_laser_bolt_e);
	register_class(classname_actor_proj_glopp, "internal", 0, 0, new_actor_proj_glopp_e);
	register_class(classname_actor_proj_gray, "internal", 0, 0, new_actor_proj_gray_e);
	register_class(classname_actor_proj_explo, "internal", 0, 0, new_actor_proj_explo_e);
	register_class(classname_actor_proj_fm_bolt, "internal", 0, 0, new_actor_proj_fm_bolt_e);
	register_class(classname_actor_proj_fm_bolt2, "internal", 0, 0, new_actor_proj_fm_bolt2_e);
	register_class(classname_actor_proj_prpg, "internal", 0, 0, new_actor_proj_prpg_e);
	register_class(classname_actor_proj_incend_grenade, "internal", 0, 0, new_actor_proj_incend_grenade_e);
	register_class(classname_actor_proj_hover_grenade, "internal", 0, 0, new_actor_proj_hover_grenade_e);
	register_class(classname_actor_proj_homing_grenade, "internal", 0, 0, new_actor_proj_homing_grenade_e);
	register_class(classname_actor_proj_homing_fragment, "internal", 0, 0, new_actor_proj_homing_fragment_e);
	register_class(classname_actor_proj_mduke_r, "internal", 0, 0, new_actor_proj_mduke_r_e);
	register_class(classname_actor_proj_mduke_torp, "internal", 0, 0, new_actor_proj_mduke_torp_e);
	register_class(classname_actor_proj_mduke_ray, "internal", 0, 0, new_actor_proj_mduke_ray_e);
	register_class(classname_actor_proj_smech_r, "internal", 0, 0, new_actor_proj_smech_r_e);
	register_class(classname_actor_weap_base, "internal", 0, 0, new_actor_weap_base_e);
	register_class(classname_actor_weap_geagle, "internal", 0, 0, new_actor_weap_geagle_e);
	register_class(classname_actor_weap_shotgun, "internal", 0, 0, new_actor_weap_shotgun_e);
	register_class(classname_actor_weap_x3000, "internal", 0, 0, new_actor_weap_x3000_e);
	register_class(classname_actor_weap_arifle, "internal", 0, 0, new_actor_weap_arifle_e);
	register_class(classname_actor_weap_pbomb, "internal", 0, 0, new_actor_weap_pbomb_e);
	register_class(classname_actor_weap_gray, "internal", 0, 0, new_actor_weap_gray_e);
	register_class(classname_actor_weap_pcannon, "internal", 0, 0, new_actor_weap_pcannon_e);
	register_class(classname_actor_weap_prpg, "internal", 0, 0, new_actor_weap_prpg_e);
	register_class(classname_particle_rain, "internal", 0, 0, new_particle_rain_e);
	register_class("particle_debris", "internal", 0, 0, new_particle_debris_e);
	register_class(classname_particle_damage, "internal", 0, 0, new_particle_damage_e);
	register_class(classname_particle_dust_gen, "internal", 0, 0, new_particle_dust_gen_e);
	register_class(classname_particle_jetwash, "internal", 0, 0, new_particle_jetwash_e);
	register_class(classname_sprite_explosion, "internal", 0, 0, new_sprite_explosion_e);
	register_class(classname_actor_groundfire, "internal", 0, 0, new_actor_groundfire_e);
	register_class("ui_slider", "internal.ui", 0, 0, new_ui_slider_e);
	register_class("ui_historyline", "internal.ui", 0, 0, new_ui_historyline_e);
	register_class("ui_inputline", "internal.ui", 0, 0, new_ui_inputline_e);
	register_class("ui_logview", "internal.ui", 0, 0, new_ui_logview_e);
	register_class("ui_group", "internal.ui", 0, 0, new_ui_group_e);
	register_class("ui_menuitem", "internal.ui", 0, 0, new_ui_menuitem_e);
	register_class("ui_modelview", "internal.ui", 0, 0, new_ui_modelview_e);
	register_class("ui_window", "internal.ui", 0, 0, new_ui_window_e);
	register_class("ui_text", "internal.ui", 0, 0, new_ui_text_e);
	register_class("ui_button", "internal.ui", 0, 0, new_ui_button_e);
	register_class("ui_frame", "internal.ui", 0, 0, new_ui_frame_e);
	register_class("ui_view", "internal.ui", 0, 0, new_ui_view_e);
	register_class("hdl_console", "internal.ui", 0, 0, new_hdl_console_e);
	register_class(classname_ui_handler_default, "internal.ui", 0, 0, new_ui_handler_default_e);
	register_class("ui_hdl_hud", "internal.ui", 0, 0, new_ui_hdl_hud_e);
	register_class("ui_hdl_mainmenu", "internal.ui", 0, 0, new_ui_hdl_mainmenu_e);
	register_class("ui_hdl_newgame", "internal.ui", 0, 0, new_ui_hdl_newgame_e);
	register_class("ui_hdl_loadgame", "internal.ui", 0, 0, new_ui_hdl_loadgame_e);
	register_class("ui_hdl_options_graphics", "internal.ui", 0, 0, new_ui_hdl_options_graphics_e);
	register_class("ui_hdl_options_game", "internal.ui", 0, 0, new_ui_hdl_options_game_e);
	register_class("ui_hdl_options_controls", "internal.ui", 0, 0, new_ui_hdl_options_controls_e);
	register_class("ui_hdl_episode", "internal.ui", 0, 0, new_ui_hdl_episode_e);
	register_class("ui_hdl_black", "internal.ui", 0, 0, new_ui_hdl_black_e);
	register_class("ui_hdl_quit", "internal.ui", 0, 0, new_ui_hdl_quit_e);
	register_class("ui_model", "internal.ui", 0, 0, new_ui_model_e);
	register_class("ui_fade_text", "internal.ui", 0, 0, new_ui_fade_text_e);
	register_class("ui_fade_image", "internal.ui", 0, 0, new_ui_fade_image_e);
	register_class("ui_button_group", "internal.ui", 0, 0, new_ui_button_group_e);
	register_class("ui_hdl_nuke", "internal.ui", 0, 0, new_ui_hdl_nuke_e);
	register_class("ui_light", "internal.ui", 0, 0, new_ui_light_e);
	register_class("ui_hdl_letterbox", "internal.ui", 0, 0, new_ui_hdl_letterbox_e);
	register_class("ui_hdl_part_end", "internal.ui", 0, 0, new_ui_hdl_part_end_e);
	register_class("ui_hdl_security_cam", "internal.ui", 0, 0, new_ui_hdl_security_cam_e);
	register_class("ui_hdl_credits", "internal.ui", 0, 0, new_ui_hdl_credits_e);
	register_class("ui_hdl_help", "internal.ui", 0, 0, new_ui_hdl_help_e);
	register_class("ui_hdl_intro", "internal.ui", 0, 0, new_ui_hdl_intro_e);
	register_class("ui_input_alphanum", "internal.ui", 0, 0, new_ui_input_alphanum_e);
	register_class("ui_hdl_delete_game", "internal.ui", 0, 0, new_ui_hdl_delete_game_e);
	register_class("ui_hdl_shortcuts", "internal.ui", 0, 0, new_ui_hdl_shortcuts_e);
	register_class("ui_hdl_msgbox", "internal.ui", 0, 0, new_ui_hdl_msgbox_e);
}

static entity_base_t *new_monkey_bar_e(const char *)
{
	return new monkey_bar_e;
}

static entity_base_t *new_seesaw_e(const char *)
{
	return new seesaw_e;
}

static entity_base_t *new_spawner_entity_e(const char *)
{
	return new spawner_entity_e;
}

static entity_base_t *new_script_entity_e(const char *)
{
	return new script_entity_e;
}

static entity_base_t *new_lens_flare_e(const char *)
{
	return new lens_flare_e;
}

static entity_base_t *new_fade_to_black_e(const char *)
{
	return new fade_to_black_e;
}

static entity_base_t *new_map_settings_e(const char *)
{
	return new map_settings_e;
}

static entity_base_t *new_utility_track_e(const char *)
{
	return new utility_track_e;
}

static entity_base_t *new_trigger_porkchopper_e(const char *)
{
	return new trigger_porkchopper_e;
}

static entity_base_t *new_trigger_queenroach_e(const char *)
{
	return new trigger_queenroach_e;
}

static entity_base_t *new_platform_entity_e(const char *)
{
	return new platform_entity_e;
}

static entity_base_t *new_mover_adv_e(const char *)
{
	return new mover_adv_e;
}

static entity_base_t *new_mover_sub_e(const char *)
{
	return new mover_sub_e;
}

static entity_base_t *new_mover_sub_train_car_e(const char *)
{
	return new mover_sub_train_car_e;
}

static entity_base_t *new_breakable_adv_e(const char *)
{
	return new breakable_adv_e;
}

static entity_base_t *new_stairs_e(const char *)
{
	return new stairs_e;
}

static entity_base_t *new_water_e(const char *)
{
	return new water_e;
}

static entity_base_t *new_wave_effector_e(const char *)
{
	return new wave_effector_e;
}

static entity_base_t *new_bobber_e(const char *)
{
	return new bobber_e;
}

static entity_base_t *new_blocker_e(const char *)
{
	return new blocker_e;
}

static entity_base_t *new_firework_spawner_e(const char *)
{
	return new firework_spawner_e;
}

static entity_base_t *new_firework_e(const char *)
{
	return new firework_e;
}

static entity_base_t *new_arrow_e(const char *)
{
	return new arrow_e;
}

static entity_base_t *new_timer_script_e(const char *)
{
	return new timer_script_e;
}

static entity_base_t *new_signaler_e(const char *)
{
	return new signaler_e;
}

static entity_base_t *new_cmp_set_e(const char *)
{
	return new cmp_set_e;
}

static entity_base_t *new_breakable_obstacle_e(const char *)
{
	return new breakable_obstacle_e;
}

static entity_base_t *new_launcher_entity_e(const char *)
{
	return new launcher_entity_e;
}

static entity_base_t *new_fader_entity_e(const char *)
{
	return new fader_entity_e;
}

static entity_base_t *new_rope_e(const char *)
{
	return new rope_e;
}

static entity_base_t *new_mover_elect_e(const char *)
{
	return new mover_elect_e;
}

static entity_base_t *new_end_part_e(const char *)
{
	return new end_part_e;
}

static entity_base_t *new_player_give_e(const char *)
{
	return new player_give_e;
}

static entity_base_t *new_player_take_e(const char *)
{
	return new player_take_e;
}

static entity_base_t *new_command_e(const char *)
{
	return new command_e;
}

static entity_base_t *new_cvar_e(const char *)
{
	return new cvar_e;
}

static entity_base_t *new_credits_e(const char *)
{
	return new credits_e;
}

static entity_base_t *new_player_start_e(const char *)
{
	return new player_start_e;
}

static entity_base_t *new_juke_box_e_16add0(const char *)
{
	return new juke_box_e_16add0;
}

static entity_base_t *new_plainsound_e(const char *)
{
	return new plainsound_e;
}

static entity_base_t *new_particles_e_140a98(const char *)
{
	return new particles_e_140a98;
}

static entity_base_t *new_actor_model_e(const char *)
{
	return new actor_model_e;
}

static entity_base_t *new_model_e(const char *)
{
	return new model_e;
}

static entity_base_t *new_barrel_e(const char *)
{
	return new barrel_e;
}

static entity_base_t *new_crate_e(const char *)
{
	return new crate_e;
}

static entity_base_t *new_activated_item_e(const char *)
{
	return new activated_item_e;
}

static entity_base_t *new_key_hole_e(const char *)
{
	return new key_hole_e;
}

static entity_base_t *new_babe_e(const char *)
{
	return new babe_e;
}

static entity_base_t *new_force_field_e(const char *)
{
	return new force_field_e;
}

static entity_base_t *new_obstacle_e(const char *)
{
	return new obstacle_e;
}

static entity_base_t *new_obstacle_mgr_e(const char *)
{
	return new obstacle_mgr_e;
}

static entity_base_t *new_jet_exhaust_e(const char *)
{
	return new jet_exhaust_e;
}

static entity_base_t *new_laser_e(const char *)
{
	return new laser_e;
}

static entity_base_t *new_roach_pod_e(const char *)
{
	return new roach_pod_e;
}

static entity_base_t *new_nuke_e(const char *)
{
	return new nuke_e;
}

static entity_base_t *new_ammo_e(const char *)
{
	return new ammo_e;
}

static entity_base_t *new_life_e(const char *)
{
	return new life_e;
}

static entity_base_t *new_key_e(const char *)
{
	return new key_e;
}

static entity_base_t *new_jetpack_e(const char *)
{
	return new jetpack_e;
}

static entity_base_t *new_gun_e(const char *)
{
	return new gun_e;
}

static entity_base_t *new_forcefield_e(const char *)
{
	return new forcefield_e;
}

static entity_base_t *new_ego_e(const char *)
{
	return new ego_e;
}

static entity_base_t *new_camera_quake_e(const char *)
{
	return new camera_quake_e;
}

static entity_base_t *new_camera_effect_explosion_e(const char *)
{
	return new camera_effect_explosion_e;
}

static entity_base_t *new_actor_explo_e(const char *)
{
	return new actor_explo_e;
}

static entity_base_t *new_actor_debris_e(const char *)
{
	return new actor_debris_e;
}

static entity_base_t *new_actor_teleffect_e(const char *)
{
	return new actor_teleffect_e;
}

static entity_base_t *new_actor_forcefield_e(const char *)
{
	return new actor_forcefield_e;
}

static entity_base_t *new_explo_effect1_e(const char *)
{
	return new explo_effect1_e;
}

static entity_base_t *new_punch_flash_e(const char *)
{
	return new punch_flash_e;
}

static entity_base_t *new_security_camera_e(const char *)
{
	return new security_camera_e;
}

static entity_base_t *new_voice_over_e(const char *)
{
	return new voice_over_e;
}

static entity_base_t *new_monst_rat_e(const char *)
{
	return new monst_rat_e;
}

static entity_base_t *new_monst_pig_e(const char *)
{
	return new monst_pig_e;
}

static entity_base_t *new_monst_fly_e(const char *)
{
	return new monst_fly_e;
}

static entity_base_t *new_monst_gator_e(const char *)
{
	return new monst_gator_e;
}

static entity_base_t *new_monst_roach_e(const char *)
{
	return new monst_roach_e;
}

static entity_base_t *new_monst_pigoid1_e(const char *)
{
	return new monst_pigoid1_e;
}

static entity_base_t *new_monst_pigoid2_e(const char *)
{
	return new monst_pigoid2_e;
}

static entity_base_t *new_monst_pigoid3_e(const char *)
{
	return new monst_pigoid3_e;
}

static entity_base_t *new_monst_gloppoid1_e(const char *)
{
	return new monst_gloppoid1_e;
}

static entity_base_t *new_monst_gloppoid2_e(const char *)
{
	return new monst_gloppoid2_e;
}

static entity_base_t *new_monst_gloppoid3_e(const char *)
{
	return new monst_gloppoid3_e;
}

static entity_base_t *new_monst_gloppoidB_e(const char *)
{
	return new monst_gloppoidB_e;
}

static entity_base_t *new_monst_ratoid1_e(const char *)
{
	return new monst_ratoid1_e;
}

static entity_base_t *new_monst_ratoid2_e(const char *)
{
	return new monst_ratoid2_e;
}

static entity_base_t *new_monst_ratoid3_e(const char *)
{
	return new monst_ratoid3_e;
}

static entity_base_t *new_monst_ratoidB_e(const char *)
{
	return new monst_ratoidB_e;
}

static entity_base_t *new_monst_gatoroid1_e(const char *)
{
	return new monst_gatoroid1_e;
}

static entity_base_t *new_monst_gatoroid2_e(const char *)
{
	return new monst_gatoroid2_e;
}

static entity_base_t *new_monst_gatoroid3_e(const char *)
{
	return new monst_gatoroid3_e;
}

static entity_base_t *new_monst_gatoroidB_e(const char *)
{
	return new monst_gatoroidB_e;
}

static entity_base_t *new_monst_roachoid1_e(const char *)
{
	return new monst_roachoid1_e;
}

static entity_base_t *new_monst_roachoid2_e(const char *)
{
	return new monst_roachoid2_e;
}

static entity_base_t *new_monst_roachoid3_e(const char *)
{
	return new monst_roachoid3_e;
}

static entity_base_t *new_monst_roachoidB_e(const char *)
{
	return new monst_roachoidB_e;
}

static entity_base_t *new_monst_femech1_e(const char *)
{
	return new monst_femech1_e;
}

static entity_base_t *new_monst_femech2_e(const char *)
{
	return new monst_femech2_e;
}

static entity_base_t *new_monst_femech3_e(const char *)
{
	return new monst_femech3_e;
}

static entity_base_t *new_monst_femechB_e(const char *)
{
	return new monst_femechB_e;
}

static entity_base_t *new_monst_hovermech1_e(const char *)
{
	return new monst_hovermech1_e;
}

static entity_base_t *new_monst_hovermech2_e(const char *)
{
	return new monst_hovermech2_e;
}

static entity_base_t *new_monst_hovermech3_e(const char *)
{
	return new monst_hovermech3_e;
}

static entity_base_t *new_monst_securitymech1_e(const char *)
{
	return new monst_securitymech1_e;
}

static entity_base_t *new_monst_securitymech2_e(const char *)
{
	return new monst_securitymech2_e;
}

static entity_base_t *new_monst_securitymech3_e(const char *)
{
	return new monst_securitymech3_e;
}

static entity_base_t *new_boss_porkchopper_e(const char *)
{
	return new boss_porkchopper_e;
}

static entity_base_t *new_boss_porkchopper_child_e(const char *)
{
	return new boss_porkchopper_child_e;
}

static entity_base_t *new_boss_queenroach_e(const char *)
{
	return new boss_queenroach_e;
}

static entity_base_t *new_boss_mechnukem_e(const char *)
{
	return new boss_mechnukem_e;
}

static entity_base_t *new_boss_mechnukem_head_e(const char *)
{
	return new boss_mechnukem_head_e;
}

static entity_base_t *new_mechnukem_crane_e(const char *)
{
	return new mechnukem_crane_e;
}

static entity_base_t *new_boss_wozma_e(const char *)
{
	return new boss_wozma_e;
}

static entity_base_t *new_monst_talker_mgr_e(const char *)
{
	return new monst_talker_mgr_e;
}

static entity_base_t *new_game_track_e(const char *)
{
	return new game_track_e;
}

static entity_base_t *new_game_track_auto_e(const char *)
{
	return new game_track_auto_e;
}

static entity_base_t *new_area_switch_e(const char *)
{
	return new area_switch_e;
}

static entity_base_t *new_area_force_e(const char *)
{
	return new area_force_e;
}

static entity_base_t *new_area_damage_e(const char *)
{
	return new area_damage_e;
}

static entity_base_t *new_area_secret_e(const char *)
{
	return new area_secret_e;
}

static entity_base_t *new_map_change_e(const char *)
{
	return new map_change_e;
}

static entity_base_t *new_area_ladder_e(const char *)
{
	return new area_ladder_e;
}

static entity_base_t *new_area_hide_e(const char *)
{
	return new area_hide_e;
}

static entity_base_t *new_area_cold_e(const char *)
{
	return new area_cold_e;
}

static entity_base_t *new_area_resist_e(const char *)
{
	return new area_resist_e;
}

static entity_base_t *new_area_waypoint_e(const char *)
{
	return new area_waypoint_e;
}

static entity_base_t *new_area_teleport_e(const char *)
{
	return new area_teleport_e;
}

static entity_base_t *new_area_flashlight_e(const char *)
{
	return new area_flashlight_e;
}

static entity_base_t *new_area_rain_e(const char *)
{
	return new area_rain_e;
}

static entity_base_t *new_area_ice_e(const char *)
{
	return new area_ice_e;
}

static entity_base_t *new_help_area_e(const char *)
{
	return new help_area_e;
}

static entity_base_t *new_area_mutate_e(const char *)
{
	return new area_mutate_e;
}

static entity_base_t *new_area_funk_e(const char *)
{
	return new area_funk_e;
}

static entity_base_t *new_actor_camera_e(const char *)
{
	return new actor_camera_e;
}

static entity_base_t *new_actor_player_e(const char *)
{
	return new actor_player_e;
}

static entity_base_t *new_flashlight_e(const char *)
{
	return new flashlight_e;
}

static entity_base_t *new_actor_mover_e(const char *)
{
	return new actor_mover_e;
}

static entity_base_t *new_actor_jetpack_e(const char *)
{
	return new actor_jetpack_e;
}

static entity_base_t *new_actor_proj_base_e(const char *)
{
	return new actor_proj_base_e;
}

static entity_base_t *new_actor_proj_plasma_e(const char *)
{
	return new actor_proj_plasma_e;
}

static entity_base_t *new_actor_proj_pbomb_e(const char *)
{
	return new actor_proj_pbomb_e;
}

static entity_base_t *new_actor_proj_pc_rocket_e(const char *)
{
	return new actor_proj_pc_rocket_e;
}

static entity_base_t *new_actor_proj_qr_barrel_e(const char *)
{
	return new actor_proj_qr_barrel_e;
}

static entity_base_t *new_actor_proj_qr_acid_e(const char *)
{
	return new actor_proj_qr_acid_e;
}

static entity_base_t *new_actor_proj_bullet_e(const char *)
{
	return new actor_proj_bullet_e;
}

static entity_base_t *new_actor_proj_laser_bolt_e(const char *)
{
	return new actor_proj_laser_bolt_e;
}

static entity_base_t *new_actor_proj_glopp_e(const char *)
{
	return new actor_proj_glopp_e;
}

static entity_base_t *new_actor_proj_gray_e(const char *)
{
	return new actor_proj_gray_e;
}

static entity_base_t *new_actor_proj_explo_e(const char *)
{
	return new actor_proj_explo_e;
}

static entity_base_t *new_actor_proj_prpg_e(const char *)
{
	return new actor_proj_prpg_e;
}

static entity_base_t *new_actor_proj_incend_grenade_e(const char *)
{
	return new actor_proj_incend_grenade_e;
}

static entity_base_t *new_actor_proj_hover_grenade_e(const char *)
{
	return new actor_proj_hover_grenade_e;
}

static entity_base_t *new_actor_proj_homing_grenade_e(const char *)
{
	return new actor_proj_homing_grenade_e;
}

static entity_base_t *new_actor_proj_homing_fragment_e(const char *)
{
	return new actor_proj_homing_fragment_e;
}

static entity_base_t *new_actor_proj_fm_bolt_e(const char *)
{
	return new actor_proj_fm_bolt_e;
}

static entity_base_t *new_actor_proj_fm_bolt2_e(const char *)
{
	return new actor_proj_fm_bolt2_e;
}

static entity_base_t *new_actor_proj_mduke_r_e(const char *)
{
	return new actor_proj_mduke_r_e;
}

static entity_base_t *new_actor_proj_mduke_torp_e(const char *)
{
	return new actor_proj_mduke_torp_e;
}

static entity_base_t *new_actor_proj_mduke_ray_e(const char *)
{
	return new actor_proj_mduke_ray_e;
}

static entity_base_t *new_actor_proj_smech_r_e(const char *)
{
	return new actor_proj_smech_r_e;
}

static entity_base_t *new_actor_weap_base_e(const char *)
{
	return new actor_weap_base_e;
}

static entity_base_t *new_actor_weap_geagle_e(const char *)
{
	return new actor_weap_geagle_e;
}

static entity_base_t *new_actor_weap_shotgun_e(const char *)
{
	return new actor_weap_shotgun_e;
}

static entity_base_t *new_actor_weap_x3000_e(const char *)
{
	return new actor_weap_x3000_e;
}

static entity_base_t *new_actor_weap_arifle_e(const char *)
{
	return new actor_weap_arifle_e;
}

static entity_base_t *new_actor_weap_pbomb_e(const char *)
{
	return new actor_weap_pbomb_e;
}

static entity_base_t *new_actor_weap_gray_e(const char *)
{
	return new actor_weap_gray_e;
}

static entity_base_t *new_actor_weap_pcannon_e(const char *)
{
	return new actor_weap_pcannon_e;
}

static entity_base_t *new_actor_weap_prpg_e(const char *)
{
	return new actor_weap_prpg_e;
}

static entity_base_t *new_particle_rain_e(const char *)
{
	return new particle_rain_e;
}

static entity_base_t *new_particle_debris_e(const char *)
{
	return new particle_debris_e;
}

static entity_base_t *new_particle_damage_e(const char *)
{
	return new particle_damage_e;
}

static entity_base_t *new_particle_dust_gen_e(const char *)
{
	return new particle_dust_gen_e;
}

static entity_base_t *new_particle_jetwash_e(const char *)
{
	return new particle_jetwash_e;
}

static entity_base_t *new_actor_gibs_e(const char *)
{
	return new actor_gibs_e;
}

static entity_base_t *new_sprite_explosion_e(const char *)
{
	return new sprite_explosion_e;
}

static entity_base_t *new_actor_groundfire_e(const char *)
{
	return new actor_groundfire_e;
}

static entity_base_t *new_ui_slider_e(const char *)
{
	return new ui_slider_e;
}

static entity_base_t *new_ui_historyline_e(const char *)
{
	return new ui_historyline_e;
}

static entity_base_t *new_ui_inputline_e(const char *)
{
	return new ui_inputline_e;
}

static entity_base_t *new_ui_logview_e(const char *)
{
	return new ui_logview_e;
}

static entity_base_t *new_ui_group_e(const char *)
{
	return new ui_group_e;
}

static entity_base_t *new_ui_menuitem_e(const char *)
{
	return new ui_menuitem_e;
}

static entity_base_t *new_ui_window_e(const char *)
{
	return new ui_window_e;
}

static entity_base_t *new_ui_text_e(const char *)
{
	return new ui_text_e;
}

static entity_base_t *new_ui_button_e(const char *)
{
	return new ui_button_e;
}

static entity_base_t *new_ui_frame_e(const char *)
{
	return new ui_frame_e;
}

static entity_base_t *new_ui_modelview_e(const char *)
{
	return new ui_modelview_e;
}

static entity_base_t *new_ui_view_e(const char *)
{
	return new ui_view_e;
}

static entity_base_t *new_hdl_console_e(const char *)
{
	return new hdl_console_e;
}

static entity_base_t *new_ui_handler_default_e(const char *)
{
	return new ui_handler_default_e;
}

static entity_base_t *new_ui_hdl_hud_e(const char *)
{
	return new ui_hdl_hud_e;
}

static entity_base_t *new_ui_hdl_mainmenu_e(const char *)
{
	return new ui_hdl_mainmenu_e;
}

static entity_base_t *new_ui_hdl_newgame_e(const char *)
{
	return new ui_hdl_newgame_e;
}

static entity_base_t *new_ui_hdl_loadgame_e(const char *)
{
	return new ui_hdl_loadgame_e;
}

static entity_base_t *new_ui_hdl_options_graphics_e(const char *)
{
	return new ui_hdl_options_graphics_e;
}

static entity_base_t *new_ui_hdl_options_game_e(const char *)
{
	return new ui_hdl_options_game_e;
}

static entity_base_t *new_ui_hdl_options_controls_e(const char *)
{
	return new ui_hdl_options_controls_e;
}

static entity_base_t *new_ui_hdl_episode_e(const char *)
{
	return new ui_hdl_episode_e;
}

static entity_base_t *new_ui_hdl_black_e(const char *)
{
	return new ui_hdl_black_e;
}

static entity_base_t *new_ui_hdl_quit_e(const char *)
{
	return new ui_hdl_quit_e;
}

static entity_base_t *new_ui_model_e(const char *)
{
	return new ui_model_e;
}

static entity_base_t *new_ui_fade_text_e(const char *)
{
	return new ui_fade_text_e;
}

static entity_base_t *new_ui_fade_image_e(const char *)
{
	return new ui_fade_image_e;
}

static entity_base_t *new_ui_button_group_e(const char *)
{
	return new ui_button_group_e;
}

static entity_base_t *new_ui_hdl_nuke_e(const char *)
{
	return new ui_hdl_nuke_e;
}

static entity_base_t *new_ui_light_e(const char *)
{
	return new ui_light_e;
}

static entity_base_t *new_ui_hdl_letterbox_e(const char *)
{
	return new ui_hdl_letterbox_e;
}

static entity_base_t *new_ui_hdl_part_end_e(const char *)
{
	return new ui_hdl_part_end_e;
}

static entity_base_t *new_ui_hdl_security_cam_e(const char *)
{
	return new ui_hdl_security_cam_e;
}

static entity_base_t *new_ui_hdl_credits_e(const char *)
{
	return new ui_hdl_credits_e;
}

static entity_base_t *new_ui_hdl_help_e(const char *)
{
	return new ui_hdl_help_e;
}

static entity_base_t *new_ui_hdl_intro_e(const char *)
{
	return new ui_hdl_intro_e;
}

static entity_base_t *new_ui_input_alphanum_e(const char *)
{
	return new ui_input_alphanum_e;
}

static entity_base_t *new_ui_hdl_delete_game_e(const char *)
{
	return new ui_hdl_delete_game_e;
}

static entity_base_t *new_ui_hdl_shortcuts_e(const char *)
{
	return new ui_hdl_shortcuts_e;
}

static entity_base_t *new_ui_hdl_msgbox_e(const char *)
{
	return new ui_hdl_msgbox_e;
}

// The loader glue; the argument is the module handle of the host.
void mem_if_init(void *);
void vfs_if_init(void *);
void r_if_init(void *);
void sys_if_init(void *);
void phys_if_init(void *);
void messages_if_init(void *);
void srv_if_init(void *);
void ui_if_init(void *);
void pml_if_init(void *);
void cmd_if_init(void *);
void vprocess_if_init(void *);
void script_if_init(void *);
void spawn_if_init(void *);
void wm_if_init(void *);
void bind_if_init(void *);
void snd_if_init(void *);
void snd2_if_init(void *);
void inp_if_init(void *);
void material_if_init(void *);
void decal_if_init(void *);
void lcl_if_init(void *);
void skmod_if_init(void *);

P3_IF(void, lcl_api_request, ());
P3_IF(void, lcl_callback, (const char *(*)(const char *)));
P3_IF(void, pml_localized, (bool));
P3_IF(dlguard_proc_t *, sys_library, (const char *, bool));
P3_IF(void *, sys_get_var, (const char *, void *, int *));
P3_IF(void, sys_register_var_ptr, (const char *, void *));
P3_IF(bool, skmod_base_transform, (const matrix_t *));
P3_IF(void, snd_distance_factor, (float));
P3_IF(void, snd_def_mm_distances, (float, float));

extern const char *module_var_name;
extern const float units_per_meter;	// 0x145b90: 52, name ours
extern float model_scale;	// 0x1869d0: units_per_meter * 0.1, name ours
const char *localize(const char *text);	// game_callbacks.cpp

extern "C" __declspec(dllexport) vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	rgb_init();
	mem_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	phys_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	srv_if_init(host->dll_handle);
	ui_if_init(host->dll_handle);
	pml_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	script_if_init(host->dll_handle);
	spawn_if_init(host->dll_handle);
	wm_if_init(host->dll_handle);
	bind_if_init(host->dll_handle);
	snd_if_init(host->dll_handle);
	snd2_if_init(host->dll_handle);
	inp_if_init(host->dll_handle);
	material_if_init(host->dll_handle);
	decal_if_init(host->dll_handle);
	lcl_if_init(host->dll_handle);
	lcl_api_request();
	lcl_callback(localize);
	pml_localized(true);
	skmod_if_init(sys_library("sys/skmod", true)->dll_handle);
	register_classes();
	if (!game_module) {
		if (sys_get_var)
			game_module = (game_module_t *)sys_get_var(module_var_name, 0, 0);
		if (!game_module) {
			game_module = new game_module_t;
			if (sys_register_var_ptr)
				sys_register_var_ptr(module_var_name, game_module);
		}
		game_module->init();
	}
	if (skmod_base_transform) {
		matrix_t m;
		m.unify();
		m.rotate(vec3_t(-90.0f, 0, 0));
		m.scale(vec3_t(model_scale, model_scale, -model_scale));
		skmod_base_transform(&m);
	}
	if (snd_distance_factor && snd_def_mm_distances) {
		snd_distance_factor(units_per_meter);
		snd_def_mm_distances(350.0f, 2000.0f);
	}
	game_module->process = new module_proc_t(handle);
	process_add(game_module->process, -1, 0, 0);
	return game_module->process;
}

extern "C" __declspec(dllexport) void DLL_game_init()
{
	game_module->create_game();
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, void *reserved)
{
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/mem_if.cpp"
#include "vexgen/vfs_if.cpp"
#include "vexgen/ui_if.cpp"
#include "vexgen/pml_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/phys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/srv_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/script_if.cpp"
#include "vexgen/spawn_if.cpp"
#include "vexgen/wm_if.cpp"
#include "vexgen/bind_if.cpp"
#include "vexgen/snd_if.cpp"
#include "vexgen/snd2_if.cpp"
#include "vexgen/inp_if.cpp"
#include "vexgen/skmod_if.cpp"
#include "vexgen/material_if.cpp"
#include "vexgen/decal_if.cpp"
#include "vexgen/lcl_if.cpp"
