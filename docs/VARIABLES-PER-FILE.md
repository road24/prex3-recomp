# Variables per original source file (reconstructed)

This list was worked out from which data each function in PIU32.EXE uses and from how Visual C++ 6 lays data out.
Files are in link order. 21 is the least number of files the evidence shows, so a large one may really be several.
[FILE-LAYOUT.md](FILE-LAYOUT.md) explains how this was tested, how far to trust it and where it is weak.

All names are the ones used in this repository, not original names. Each file is titled after our source files that hold its functions.

- `*` after a name: no function of that file uses it. It is placed there by its position only.
- "(+n files)" after a name: n other files use it too.

## File 01: anim_texture, vsl_material

- Runs from `static_init_anim_textures_500` to `vsl_get_blank_material_slot` (9 functions)
- Why a file starts here: it is the first game function

**Constants (1)**

- `float 0.3333333` * (+1 file)

## File 02: vsl_material, sgl_material

- Runs from `vsl_load_material` to `sgl_delete_material` (17 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Variables that start as zero (6)**

- `g_vsl_material_used` (+1 file)
- `g_vsl_material_slots` (+2 files)
- `g_sgl_material_names`
- `g_sgl_materials` (+1 file)
- `g_sgl_material_used` (+1 file)
- `g_sgl_material_count` (+3 files)

## File 03: sgl_material, vsl_model

- Runs from `apply_material_gl_state` to `vsl_model_draw` (15 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Constants (2)**

- `float 0.99`
- `float 1` * (+4 files)

## File 04: vsl_model

- Runs from `vsl_mesh_load` to `vsl_mesh_free` (4 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

## File 05: vsl_model, anim_texture

- Runs from `vsl_mesh_draw` to `anim_texture_bind_frame` (6 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Variables that start as zero (1)**

- `g_sgl_registry_color_count` (+1 file)

## File 06: sgl_texture, anim_texture, text_util

- Runs from `sgl_registry_file_name` to `str_to_lower_inplace` (23 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Variables that start as zero (14)**

- `g_sgl_internalformat_override`
- `g_sgl_internalformat_override_enable`
- `g_sgl_registry_alpha_files` (+1 file)
- `g_sgl_texture_alpha_names`
- `g_sgl_texture_count`
- `g_sgl_png_ex_file`
- `g_sgl_texture_color_names`
- `g_sgl_registry_color_files` (+1 file)
- `g_sgl_registry_alpha_count`
- `g_sgl_texture_gl_ids` (+1 file)
- `g_sgl_images`
- `g_sgl_texture_refcount` (+1 file)
- `g_split_path_field_lengths` (+1 file)
- `g_split_path_fields` (+1 file)

## File 07: text_util, vsl_scene

- Runs from `init_stub_returns_1` to `draw_vsl_scene` (7 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Variables that start as zero (4)**

- `g_vsl_models` (+1 file)
- `g_vsl_scene_frame_count` (+1 file)
- `g_vsl_scene_frames`
- `g_vsl_model_count` (+1 file)

## File 08: vsl_scene, bga, log

- Runs from `unload_vsl_scene` to `static_dtor_log_object` (17 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Initialised variables (2)**

- `g_bga_color_scale`
- `g_bga_alpha_scale`

**Variables that start as zero (2)**

- `g_bga_file_name`
- `g_bga_file_magic`

## File 09: keyboard, system

- Runs from `load_piukey_config` to `draw_debug_status_line` (12 functions)
- Why a file starts here: its data starts a new block

**Initialised variables (3)**

- `g_scene_state` (+7 files)
- `g_dir_suffixes`
- `g_unreferenced_string_ptrs` *

**Variables that start as zero (52)**

- `g_attract_cycle_index` (+1 file)
- `g_bga_result` * (+1 file)
- `g_bga_scene` * (+4 files)
- `g_credit_display_frame_counter` * (+1 file)
- `g_sprite_arrow545` (+1 file)
- `g_sprite_arrow542` (+3 files)
- `g_sprite_arrow544` (+1 file)
- `g_sprite_arrow541` (+2 files)
- `g_sprite_arrow543` (+1 file)
- `g_start_directory`
- `g_last_frame_tick240` * (+1 file)
- `g_sprite_01` (+1 file)
- `g_sprite_02` (+1 file)
- `g_sprite_w03` (+1 file)
- `g_sprite_w04`
- `g_sprite_03` (+1 file)
- `g_sprite_04` (+1 file)
- `g_sprite_05` (+1 file)
- `g_sprite_w05` (+1 file)
- `g_frame_count` * (+1 file)
- `g_piukey_scancodes`
- `g_file_read_timeout_count` * (+2 files)
- `g_key_char` * (+2 files)
- `g_dir_change_path`
- `g_sprite_hd01` (+1 file)
- `g_sprite_hd02` (+1 file)
- `g_sprite_hd03` (+1 file)
- `g_sprite_hd05` (+1 file)
- `g_bga_stage_transition` * (+1 file)
- `g_bga_song_select` * (+2 files)
- `g_demo_song_counter`
- `g_sprite_w01` (+1 file)
- `g_sprite_w02` (+1 file)
- `g_post_display_value` * (+1 file)
- `g_sprite_arrowetc` (+1 file)
- `g_sprite_bt_mc01` (+1 file)
- `g_sprite_bt_mc02`
- `g_coin2_poll_result` * (+1 file)
- `g_uptime_seconds` * (+1 file)
- `g_coin1_poll_result` * (+1 file)
- `g_coin_units` * (+1 file)
- `g_game_input_up` * (+1 file)
- `g_game_input` (+8 files)
- `g_dec00_texture` (+1 file)
- `g_log_object` (+6 files)
- `g_sprite_m01` (+1 file)
- `g_sprite_m02` (+1 file)
- `g_sprite_m03`
- `g_sprite_m04` (+1 file)
- `g_sprite_m05` (+1 file)
- `g_debug_status_line_text`
- `g_init_subsystems_write_only_1`

## File 10: system, credit, timer, highscore, console, log, font, han, big_font, name_entry

- Runs from `draw_fps_overlay` to `find_highscore_rank` (67 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Initialised variables (14)**

- `g_console_commands`
- `g_ascii_font_8x16`
- `g_hangul_initial_glyphs`
- `g_hangul_vowel_glyphs`
- `g_hangul_final_glyphs`
- `g_ks_to_johab`
- `g_johab_initial_index`
- `g_johab_vowel_index`
- `g_johab_final_index`
- `g_hangul_initial_set_no_final`
- `g_hangul_initial_set_with_final`
- `g_hangul_final_set`
- `g_big_font_glyph_col`
- `g_big_font_glyph_row`

**Variables that start as zero (33)**

- `g_file_load_error_count` (+1 file)
- `g_sprite_arrowf` (+2 files)
- `g_key_scancode` (+2 files)
- `g_game_input_stat` (+4 files)
- `g_file_load_count` (+1 file)
- `g_media_tick`
- `g_uptime_ticks`
- `g_scene_timer_ticks`
- `g_stage_number` * (+5 files)
- `g_draw_fps` (+1 file)
- `g_han` * (+4 files)
- `g_dir_suffix_index` * (+1 file)
- `g_screenshot_index` * (+1 file)
- `g_fps_value`
- `g_fps_frame_count`
- `g_fps_last_tick`
- `g_empty_string` (+1 file)
- `g_console_history_count`
- `g_console_token`
- `g_console_blink_frame`
- `g_console_lines`
- `g_console_input`
- `g_console_history`
- `g_console_cursor`
- `g_console_argc` (+1 file)
- `g_console_argv` (+1 file)
- `g_console_history_pos`
- `g_console_insert_mode`
- `g_console_open`
- `g_font_printf_buffer`
- `g_font_texture` (+3 files)
- `g_hangul_glyph_buffer`
- `g_han_char_bytes`

**Constants (18)**

- `float 57`
- `double 0.20000000298`
- `float 0.01` (+1 file)
- `float 0.1796875`
- `float 0.3046875`
- `float 0.0546875`
- `class table of LogObject`
- `float 0.05859375`
- `float 0.03125`
- `class table of Han`
- `float 16` (+1 file)
- `float 8` (+1 file)
- `float 34`
- `float 0.00390625` (+3 files)
- `float 64`
- `float 17` (+1 file)
- `float 24`
- `float 20` (+2 files)

## File 11: name_entry, highscore, attract

- Runs from `name_entry_init` to `play_attract_light_pattern` (15 functions)
- Why a file starts here: its data starts a new block

**Initialised variables (6)**

- `g_big_font_charset` (+1 file)
- `g_name_wheel_scroll_enabled`
- `g_name_wheel_x`
- `g_name_wheel_y`
- `g_name_wheel_scale`
- `g_attract_light_patterns`

**Variables that start as zero (17)**

- `g_name_entry_write_only_0`
- `g_big_font_textures` (+1 file)
- `g_name_entry_write_only_11`
- `g_big_font_20px_buffer` * (+1 file)
- `g_name_entry_p2_pending`
- `g_name_entry_p1_pending`
- `g_name_wheel_repeat`
- `g_ranking_frame`
- `g_highscore_view_scores`
- `g_name_entry_cursor`
- `g_ranking_sub_frame`
- `g_name_entry_p2_name`
- `g_name_entry_p1_name`
- `g_name_entry_frame_sprite`
- `g_name_wheel_index`
- `g_big_font_24px_buffer` * (+1 file)
- `g_highscore_view_names` (+1 file)

**Constants (21)**

- `float 3.5`
- `float 74`
- `float 400`
- `float 0.5` (+2 files)
- `float 424`
- `float 1045`
- `float 800`
- `float 245`
- `float 250`
- `float 25`
- `float 0.09765625`
- `float 0.05` (+1 file)
- `double 11`
- `double 1.5`
- `float 132`
- `float 480`
- `float 0.06667`
- `float 0.02083333`
- `float 0` (+2 files)
- `float 48`
- `float 0.03333334` (+1 file)

## File 12: attract

- Runs from `warning_screen_init` to `start_screen_init` (7 functions)
- Why a file starts here: its data starts a new block

**Variables that start as zero (3)**

- `g_start_music_started` (+1 file)
- `g_attract_frame` (+1 file)
- `g_start_fade_frame` (+1 file)

## File 13: attract, hud

- Runs from `start_screen_frame` to `draw_digit_font_tga` (15 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Initialised variables (1)**

- `g_start_screen_frame_base`

**Variables that start as zero (1)**

- `g_start_join_frame` (+2 files)

**Constants (6)**

- `float 0.65625`
- `float 0.1757812`
- `float 0.171875`
- `float 0.2851562`
- `float 0.1210938`
- `float 0.125` (+1 file)

## File 14: hud, play_draw, play_judge, step_mode, stage, result

- Runs from `draw_number_rolling` to `next_stage_transition_frame` (50 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Initialised variables (14)**

- `g_p1_scroll_speed` (+1 file)
- `g_p2_scroll_speed` (+1 file)
- `g_p1_high_speed` (+2 files)
- `g_p2_high_speed` (+2 files)
- `g_game_flags` (+7 files)
- `g_panel_flash_alpha`
- `g_judgment_x`
- `g_judgment_stepgw_scale`
- `g_judgment_fade_x_scale`
- `g_panel_column`
- `g_panel_input_mask`
- `g_p1_speed_step`
- `g_p2_speed_step`
- `g_gauge_beat_pulse`

**Variables that start as zero (48)**

- `g_autoplay` (+1 file)
- `g_lightmap_block`
- `g_draw_row`
- `g_players` (+1 file)
- `g_stage_media_tick`
- `g_stage_audio_name_override`
- `g_stage_path_buffer`
- `g_stage_cleared`
- `g_testmode_loop_count`
- `g_media_tick_prev`
- `g_stage_scene_frame` (+1 file)
- `g_testmode` (+1 file)
- `g_stage_from_play_command`
- `g_stage_score_judge`
- `g_beat_phase`
- `g_testmode_song_index` (+1 file)
- `g_lightmap_flash_frames`
- `g_stage_bg_is_vsl`
- `g_hit_effect_frame`
- `g_panel_flash_frame`
- `g_result_frame`
- `g_lightmap_prev_block`
- `g_lightmap_block_elapsed`
- `g_p1_target_speed`
- `g_p2_target_speed`
- `g_gauge_factor_miss_delta`
- `g_judge_windows`
- `g_row_timer_base_00ed5340`
- `g_gauge_factor_max`
- `g_lightmap_row`
- `g_row_timers`
- `g_draw_block`
- `g_block_start_offset`
- `g_mode_flags` (+3 files)
- `g_p2_mode_flags` (+3 files)
- `g_gauge_factor_min`
- `g_testmode_mode_index` (+1 file)
- `g_media_tick_delta`
- `g_hold_active`
- `g_lightmap_scroll_row`
- `g_lightmap_row_base`
- `g_lightmap_scroll_row_prev`
- `g_lightmap_row_position`
- `g_scroll_row`
- `g_judge_row_base`
- `g_scroll_row_prev`
- `g_draw_row_position`
- `g_arrow_anim_frame` (+1 file)

**Constants (66)**

- `float 0.04166667`
- `double 0.800000011921` (+1 file)
- `double 0.01875`
- `float -3`
- `float 4` (+1 file)
- `float 5`
- `float -5`
- `double 2.4`
- `double 6.94444444444e-05`
- `float 60`
- `float 18`
- `float -23`
- `float 13`
- `float -18`
- `float -13`
- `float -8`
- `float -25`
- `float 15` (+1 file)
- `float -20`
- `float 10` (+1 file)
- `float -15`
- `float -10`
- `float 22`
- `float -27`
- `float -22`
- `float 12`
- `float -17`
- `float 7`
- `float -12`
- `float 0.008333334`
- `float 3`
- `double 180`
- `float 56`
- `float 46`
- `float -0.001`
- `float 52`
- `float 30` (+1 file)
- `double 56`
- `double 0.001`
- `float -60`
- `float 520`
- `float 0.01666667`
- `float 256`
- `float 196`
- `float 376`
- `float 0.001`
- `double 0`
- `float 0.9`
- `float 0.03`
- `float 0.6`
- `float 0.6367188`
- `float 0.1875`
- `float 0.15625`
- `float 70`
- `float 320`
- `float -256`
- `float 0.613`
- `double 1` (+1 file)
- `float 0.59`
- `float 0.1` (+2 files)
- `float 23.11`
- `float 0.7`
- `float 0.8`
- `float -22.72`
- `double 10` (+1 file)
- `double 0.9`

## File 15: stage_cfg

- Runs from `stage_cfg_parse_slot` to `stage_cfg_parse_mode` (3 functions)
- Why a file starts here: its data starts a new block

## File 16: stage_cfg, song_select

- Runs from `load_stage_cfg` to `clear_step_code_buffer6` (7 functions)
- Why a file starts here: its data starts a new block

## File 17: song_select, title_card, setup

- Runs from `check_step_codes_p1` to `setup_menu_frame` (33 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Initialised variables (9)**

- `g_step_codes_9`
- `g_step_codes_5`
- `g_step_code_reset`
- `g_song_list_mode` (+1 file)
- `g_prev_select_channel` (+1 file)
- `g_stage_cfg_delimiters` * (+1 file)
- `g_song_select_layer_frame_base`
- `g_song_banners`
- `g_title_card_color`

**Variables that start as zero (37)**

- `g_song_select_centre_pressed`
- `g_title_card_name`
- `g_song_list_count`
- `g_demo_step_args`
- `g_song_select_frame_counter_00ed542c`
- `g_song_select_last_beep`
- `g_song_list`
- `g_song_select_list_frame` (+1 file)
- `g_step_code_buffer9` (+1 file)
- `g_song_select_run_command`
- `g_png_mem_data`
- `g_stage_cfg_token` * (+2 files)
- `g_song_list_cursor` (+1 file)
- `g_song_select_bg_frame`
- `g_song_select_digit_textures`
- `g_title_card_path`
- `g_song_select_move_frame` (+1 file)
- `g_step_code_buffer5` (+1 file)
- `g_song_mode_lists` (+3 files)
- `g_step_code_buffer6` (+1 file)
- `g_difficulty_icon_sprite` (+1 file)
- `g_stage_cfg_line` * (+1 file)
- `g_stage_slots` (+2 files)
- `g_song_preview_playing`
- `g_png_mem_pos`
- `g_song_table` (+3 files)
- `g_demo_run_command`
- `g_difficulty_icon_nightmare_sprite` (+1 file)
- `g_song_select_seconds_left`
- `g_song_count` (+4 files)
- `g_stage_slot_count` * (+2 files)
- `g_song_mode_list_count` * (+2 files)
- `g_select_channel` (+3 files)
- `g_song_select_highlight_panel`
- `g_wheel_scroll_direction` (+1 file)
- `g_demo_use_hard_list` (+1 file)
- `g_setup_main_cursor` (+1 file)

**Constants (25)**

- `float 110`
- `float 175`
- `float 588`
- `float 604`
- `float 572`
- `double 0.01`
- `double 110`
- `double 5.5`
- `double -110`
- `double 5`
- `float 620`
- `float 556`
- `double 175`
- `double 3.25`
- `double 0.25`
- `double 0.649999976158`
- `double -175`
- `float 636`
- `float 540`
- `double 0.5`
- `double 0.0075`
- `double 235`
- `double 3`
- `double 0.025`
- `double 1.2`

## File 18: setup, stx, texture_manager, sprite, version, io_arcade, dsound

- Runs from `set_default_game_options` to `release_direct_sound` (74 functions)
- Why a file starts here: a repeated start-up initialiser appears just after its first function

**Initialised variables (9)**

- `g_screen_test_colors` (+1 file)
- `g_sound_test_wave`
- `g_sound_test_song`
- `g_eeprom_test_passed`
- `g_sound_test_menu_text`
- `g_clear_bookkeeping_text`
- `g_bookkeeping_menu_text`
- `g_coin1_debounce`
- `g_coin2_debounce`

**Variables that start as zero (47)**

- `g_setup_clear_cursor` (+1 file)
- `g_setup_cursor` (+1 file)
- `g_statistics_order` (+1 file)
- `g_setup_page` (+1 file)
- `g_setup_text_english` (+1 file)
- `g_eeprom_test_readback`
- `g_eeprom_image` (+6 files)
- `g_setup_lock_ok_count`
- `g_setup_lock_err_count`
- `g_setup_eeprom_test_done`
- `g_setup_io_test_frame`
- `g_stx_light_blocks` (+1 file)
- `g_stx_light_block_counts`
- `g_stx_header`
- `g_stx_chart_first4`
- `g_stx_blocks` (+1 file)
- `g_stx_block_counts`
- `g_stx_packed_size`
- `g_stx_unpacked_size`
- `g_tm_palette`
- `g_tm_png_res_handle`
- `g_spr_token`
- `g_tm_slots`
- `g_sp2_line`
- `g_tm_paletted_supported`
- `g_tm_full_count`
- `g_tm_load_count`
- `g_tm_pixel_buffer` (+1 file)
- `g_tm_init_write_only_0`
- `g_spr_texture_name`
- `g_spr_line`
- `g_tm_load_tag`
- `g_tm_png_path`
- `g_tm_wrap_mode`
- `g_glColorTable`
- `g_input_released`
- `g_ccfl_cmd`
- `g_p1_sensor`
- `g_input_held`
- `g_p2_sensor`
- `g_input_held_prev`
- `g_input_pressed`
- `g_sensor_scan_phase`
- `g_coin1_switch_prev`
- `g_coin2_switch_prev`
- `g_wave_sound_buffers` (+7 files)
- `g_direct_sound` (+1 file)

## File 19: dsound, eeprom, gl_window

- Runs from `init_direct_sound` to `set_fullscreen_display_mode` (29 functions)
- Why a file starts here: its data starts a new block

**Initialised variables (1)**

- `g_port_2ae_eeprom_shadow`

**Constants (1)**

- `text "WAVE"`

## File 20: gl_window, ioport, lockchip, media_player, decode

- Runs from `kill_gl_window` to `lockchip_decrypt_buffer` (28 functions)
- Why a file starts here: its data starts a new block

**Initialised variables (8)**

- `g_window_mode` (+1 file)
- `g_pixel_format_template`
- `lpCaption`
- `g_port_2ae_shadow`
- `g_lockchip_test_challenges`
- `g_lockchip_test_responses`
- `g_lockchip_test_lengths`
- `g_current_res_pack` * (+5 files)

**Variables that start as zero (12)**

- `g_window_width` (+1 file)
- `g_window_height` (+1 file)
- `g_main_hdc` (+4 files)
- `g_gl_render_context`
- `g_pixel_format_template_init_guard`
- `g_giveio_handle`
- `g_lockchip_test_challenge`
- `g_lockchip_test_response`
- `g_lockchip_test_fail_count`
- `g_lockchip_test_pass_count`
- `g_lockchip_test_count`
- `g_decode_key_stream`

**Constants (8)**

- `class table of MediaPlayer`
- `double 240` * (+1 file)
- `exception table of WinMain` * (+1 file)
- `interface ID IMediaEvent`
- `interface ID IMediaControl`
- `class ID FilterGraph`
- `interface ID IGraphBuilder`
- `interface ID IMediaPosition`

## File 21: decode, music, respack, exfile, winmain

- Runs from `decode_file` to `gluPerspective` (37 functions)
- Why a file starts here: its data starts a new block

**Variables that start as zero (25)**

- `g_music_sync_tick`
- `g_decode_key_block` (+1 file)
- `g_work_buffer` (+2 files)
- `g_audio_aud_path`
- `g_media_player`
- `g_audio_d_aud_path`
- `g_ex_file_header`
- `g_ovr_overlapped`
- `g_ex_file_handles`
- `g_ex_file_entries`
- `g_res_handles`
- `g_res_pack`
- `g_ex_file_handle`
- `g_main_hinstance` (+1 file)
- `g_window_title` (+1 file)
- `g_main_hwnd` (+4 files)
- `g_mm_timer_last_tick240`
- `lpPathName`
- `g_kb_p1_step_pressed` (+1 file)
- `g_kb_p2_step_pressed` (+1 file)
- `g_mm_timer_id`
- `g_kb_p1_step_held`
- `g_kb_p2_step_held`
- `g_window_active`
- `g_mm_timer_ms_count`
