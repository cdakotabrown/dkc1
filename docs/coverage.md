# What was compared
Made by `tools/left.py --coverage`, never by hand. The kinds are explained at the top of the tool and in docs/frames.md.

Compared: 46885 of 51918 decoded instructions, 90.3 %, on 2026-12-25 (the newest cover file), with `tools/ccheck.py <area> --cover FILE` (bit 8: ran on the original's side of a call that was compared).
Cover files: build/check/acc/cover_e1.bin, build/check/acc/cover_fr.bin, build/check/acc/cover_gr.bin, build/check/acc/cover_ld.bin, build/check/acc/cover_ldD.bin, build/check/acc/cover_ldE.bin, build/check/acc/cover_ldF.bin, build/check/acc/cover_lr.bin, build/check/acc/cover_pl.bin, build/check/acc/cover_sc.bin, build/frames/cover_final.bin, build/frames/cover_trec1.bin, build/frames/cover_trec2.bin, build/frames/cover_trec3.bin, build/frames/cover_all.bin, build/frames/cover_forced.bin.

| area | instructions | in a NATIVE routine and compared | in a NATIVE routine, never compared | compared as part of a caller | held by a comment only | in a file's range only | in no C |
|---|---|---|---|---|---|---|---|
| kernel | 562 | 546 | 6 | 10 | 0 | 0 | 0 |
| levelrun | 4774 | 4662 | 58 | 54 | 0 | 0 | 0 |
| screens | 6083 | 5611 | 162 | 299 | 11 | 0 | 0 |
| ground | 7430 | 4391 | 32 | 2982 | 7 | 18 | 0 |
| loader | 5222 | 2242 | 10 | 2297 | 5 | 668 | 0 |
| enemies1 | 5276 | 3731 | 22 | 1433 | 0 | 59 | 31 |
| enemies2 | 5486 | 1977 | 462 | 2021 | 19 | 0 | 1007 |
| objects | 5405 | 3818 | 685 | 757 | 0 | 0 | 145 |
| player | 6272 | 5676 | 355 | 230 | 0 | 10 | 1 |
| things | 5408 | 1446 | 254 | 2702 | 449 | 0 | 557 |

## Functions
Each routine with a NATIVE line: how many of its instructions a compared call has run.

| function | ROM | compared n/m | by |
|---|---|---|---|
| start | $808000 | 53/53 | tools/ccheck.py, c/frames_kernel.c |
| restart | $808047 | 17/17 | tools/ccheck.py, c/frames_kernel.c |
| enter_level | $808070 | 20/20 | tools/ccheck.py, c/frames_kernel.c |
| level_frame | $8080A9 | 40/41 | tools/ccheck.py, c/frames_kernel.c |
| lose_life | $80812F | 17/17 | tools/ccheck.py, c/frames_kernel.c |
| leave_for_map | $808157 | 13/13 | tools/ccheck.py, c/frames_kernel.c |
| next_step_far | $8081BF | 2/2 | tools/ccheck.py, c/frames_kernel.c |
| start_step_list_far | $8081C3 | 2/2 | tools/ccheck.py, c/frames_kernel.c |
| start_step_list | $8081C7 | 3/3 | tools/ccheck.py, c/kernel.c |
| next_step | $8081CF | 9/9 | tools/ccheck.py, c/kernel.c |
| stop_interrupts | $8081F3 | 5/5 | tools/ccheck.py, c/kernel.c |
| begin_level_steps | $80822C | 30/30 | tools/ccheck.py, c/frames_kernel.c |
| load_chosen_level | $8082AF | 14/16 | tools/ccheck.py, c/levelrun_start.c |
| load_level_again | $8082D2 | 0/12 | tools/ccheck.py, c/levelrun_start.c |
| note_level | $8082EB | 11/11 | tools/ccheck.py, c/levelrun_start.c |
| load_level_parts | $808301 | 20/20 | tools/ccheck.py, c/levelrun_start.c |
| load_level_parts_again | $808344 | 0/10 | tools/ccheck.py, c/levelrun_start.c |
| clear_for_level | $808367 | 21/21 | tools/ccheck.py, c/levelrun_start.c |
| take_animal_along | $80839D | 17/17 | tools/ccheck.py, c/levelrun_start.c |
| begin_game | $8083C5 | 6/6 | tools/ccheck.py, c/levelrun_start.c |
| finish_loading | $8083D3 | 45/50 | tools/ccheck.py, c/levelrun_start.c |
| set_up_specials | $80845B | 43/43 | tools/ccheck.py, c/levelrun_start.c |
| make_kongs | $8084D0 | 23/23 | tools/ccheck.py, c/levelrun_start.c |
| set_kong_priority | $808517 | 12/12 | tools/ccheck.py, c/levelrun_start.c |
| take_back_palette | $808535 | 5/5 | tools/ccheck.py, c/levelrun_start.c |
| first_kong_swims | $808540 | 19/19 | tools/ccheck.py, c/levelrun_start.c |
| second_kong_swims | $80856C | 2/2 | tools/ccheck.py, c/levelrun_start.c |
| second_kong_comes | $808571 | 37/37 | tools/ccheck.py, c/levelrun_start.c |
| first_kong_comes | $8085CB | 84/84 | tools/ccheck.py, c/levelrun_start.c |
| animal_script | $80869A | 19/19 | tools/ccheck.py, c/levelrun_start.c |
| let_them_in | $8086C5 | 16/16 | tools/ccheck.py, c/levelrun_start.c |
| start_shot_in | $8086E3 | 35/35 | tools/ccheck.py, c/levelrun_start.c |
| start_running_left | $808739 | 5/5 | tools/ccheck.py, c/levelrun_start.c |
| start_with_animal_9 | $808747 | 5/5 | tools/ccheck.py, c/levelrun_start.c |
| start_with_animal_11 | $808753 | 5/5 | tools/ccheck.py, c/levelrun_start.c |
| start_with_animal_10 | $80875F | 5/5 | tools/ccheck.py, c/levelrun_start.c |
| start_with_animal_12 | $80876B | 10/10 | tools/ccheck.py, c/levelrun_start.c |
| wish_animal | $808781 | 7/7 | tools/ccheck.py, c/levelrun_start.c |
| start_running_right | $80878F | 58/58 | tools/ccheck.py, c/levelrun_start.c |
| start_walking_2 | $808824 | 3/3 | tools/ccheck.py, c/levelrun_start.c |
| start_walking | $80882C | 49/49 | tools/ccheck.py, c/levelrun_start.c |
| way_out | $8088A8 | 29/35 | tools/ccheck.py, c/levelrun_start.c |
| start_standing | $8088F6 | 8/8 | tools/ccheck.py, c/levelrun_start.c |
| make_things_of_room | $80890C | 12/12 | tools/ccheck.py, c/levelrun_start.c |
| start_swimming | $808929 | 12/12 | tools/ccheck.py, c/levelrun_start.c |
| picture_off | $808943 | 5/5 | tools/ccheck.py, c/levelrun_start.c |
| send_snow | $8089B4 | 203/203 | tools/ccheck.py, c/levelrun_vblank.c |
| send_jungle | $808C1C | 40/40 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_jungle | $808C80 | 43/43 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_snow | $808CF0 | 39/39 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_tree_tops | $808D53 | 44/44 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_water | $808DC4 | 51/51 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_cave | $808E48 | 94/94 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_treasure | $808F38 | 43/43 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_lamps | $808FAC | 38/38 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_mist | $80900E | 35/35 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_mine | $80906C | 41/41 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_torches | $8090D3 | 45/45 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_lantern | $809147 | 36/36 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_dark_mine | $8091A6 | 36/36 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_factory | $809205 | 53/53 | tools/ccheck.py, c/levelrun_vblank.c |
| send_big_thing | $809288 | 75/75 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_temple | $809336 | 60/60 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_ice | $8093C5 | 54/54 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_dark_factory | $809456 | 54/54 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_village | $8094DC | 47/47 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_forest | $809553 | 46/46 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_boss | $8095C6 | 29/29 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_ship | $809614 | 80/80 | tools/ccheck.py, c/levelrun_vblank.c |
| vblank_house | $8096D4 | 30/30 | tools/ccheck.py, c/levelrun_vblank.c |
| run_level | $809723 | 8/8 | tools/ccheck.py, c/levelrun_frame.c |
| logic_jungle | $809738 | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_jungle | $809745 | 9/9 | tools/ccheck.py, c/levelrun_frame.c |
| logic_cave | $809766 | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| frame_cave | $809773 | 12/12 | tools/ccheck.py, c/levelrun_frame.c |
| logic_water | $80979C | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_water | $8097A9 | 12/12 | tools/ccheck.py, c/levelrun_frame.c |
| logic_snow | $8097D1 | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| frame_snow | $8097DE | 9/9 | tools/ccheck.py, c/levelrun_frame.c |
| logic_mine | $8097FA | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_mine | $809807 | 8/8 | tools/ccheck.py, c/levelrun_frame.c |
| logic_torches | $80982F | 8/8 | tools/ccheck.py, c/levelrun_frame.c |
| frame_torches | $80983C | 6/6 | tools/ccheck.py, c/levelrun_frame.c |
| logic_lamps | $809850 | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_lamps | $80985D | 8/8 | tools/ccheck.py, c/levelrun_frame.c |
| logic_mist | $80987A | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_mist | $809887 | 9/9 | tools/ccheck.py, c/levelrun_frame.c |
| logic_dark_mine | $8098A5 | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| frame_dark_mine | $8098B2 | 11/12 | tools/ccheck.py, c/levelrun_frame.c |
| logic_factory | $8098DA | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_factory | $8098E7 | 11/11 | tools/ccheck.py, c/levelrun_frame.c |
| logic_temple | $80990A | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| frame_temple | $809917 | 11/11 | tools/ccheck.py, c/levelrun_frame.c |
| logic_ice | $80993D | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_ice | $80994A | 13/13 | tools/ccheck.py, c/levelrun_frame.c |
| logic_dark_factory | $809972 | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| frame_dark_factory | $80997F | 9/9 | tools/ccheck.py, c/levelrun_frame.c |
| logic_village | $8099A1 | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_village | $8099AE | 7/7 | tools/ccheck.py, c/levelrun_frame.c |
| logic_forest | $8099C5 | 4/4 | tools/ccheck.py, c/levelrun_frame.c |
| frame_forest | $8099D2 | 7/7 | tools/ccheck.py, c/levelrun_frame.c |
| logic_boss | $8099E9 | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| frame_boss | $8099F6 | 7/7 | tools/ccheck.py, c/levelrun_frame.c |
| logic_ship | $809A10 | 14/14 | tools/ccheck.py, c/levelrun_frame.c |
| frame_ship | $809A30 | 62/62 | tools/ccheck.py, c/levelrun_frame.c |
| logic_house | $809AB6 | 8/8 | tools/ccheck.py, c/levelrun_frame.c |
| frame_house | $809ACA | 5/5 | tools/ccheck.py, c/levelrun_frame.c |
| step_nothing | $809ADA | 1/1 | tools/ccheck.py, c/frames_kernel.c |
| scroll_clouds | $809ADB | 30/30 | tools/ccheck.py, c/levelrun_frame.c |
| run_pause | $809B0D | 34/47 | tools/ccheck.py, c/levelrun_frame.c |
| end_pause | $809B86 | 7/7 | tools/ccheck.py, c/levelrun_frame.c |
| forget_ways_back | $809B9A | 6/6 | tools/ccheck.py, c/levelrun_frame.c |
| which_kong_far | $809BAA | 2/2 | tools/ccheck.py, c/levelrun_camera.c |
| which_kong | $809BAE | 8/8 | tools/ccheck.py, c/levelrun_camera.c |
| run_shaking | $809BBE | 27/27 | tools/ccheck.py, c/levelrun_camera.c |
| run_camera | $809BFA | 40/40 | tools/ccheck.py, c/levelrun_camera.c |
| limit_camera | $809C9D | 25/25 | tools/ccheck.py, c/levelrun_camera.c |
| follow_x | $809CDE | 124/124 | tools/ccheck.py, c/levelrun_camera.c |
| start_camera | $809E2C | 101/103 | tools/ccheck.py, c/levelrun_camera.c |
| read_row_any | $809F30 | 12/12 | tools/ccheck.py, c/levelrun_camera.c |
| read_column_any | $809F4F | 11/13 | tools/ccheck.py, c/levelrun_camera.c |
| has_two_layers | $809F6F | 8/8 | tools/ccheck.py, c/levelrun_camera.c |
| draw_ship | $809F7E | 15/15 | tools/ccheck.py, c/levelrun_camera.c |
| look_y | $809FA8 | 40/40 | tools/ccheck.py, c/levelrun_camera.c |
| follow_y | $80A069 | 1/1 | tools/ccheck.py, c/levelrun_camera.c |
| glide_y | $80A06C | 103/103 | tools/ccheck.py, c/levelrun_camera.c |
| limit_y | $80A152 | 8/8 | tools/ccheck.py, c/levelrun_camera.c |
| draw_sprites | $80A15E | 56/56 | tools/ccheck.py, c/levelrun_sprites.c |
| reset_draw_order | $80A202 | 8/8 | tools/ccheck.py, c/frames.c |
| hide_unused_sprites | $80A211 | 12/12 | tools/ccheck.py, c/kernel.c |
| read_pads | $80A265 | 48/48 | tools/ccheck.py, c/kernel.c |
| send_sprite_palette | $80A2DB | 37/37 | tools/ccheck.py, c/levelrun_vblank.c |
| draw_bananas | $80A34F | 156/161 | tools/ccheck.py, c/levelrun_sprites.c |
| draw_bubbles | $80A4A7 | 50/50 | tools/ccheck.py, c/levelrun_sprites.c |
| draw_small_objects | $80A50D | 31/31 | tools/ccheck.py, c/levelrun_sprites.c |
| run_letters | $80A74D | 39/39 | tools/ccheck.py, c/levelrun_sprites.c |
| show_letter | $80A7B2 | 9/9 | tools/ccheck.py, c/levelrun_sprites.c |
| draw_ropes | $80A7C8 | 23/23 | tools/ccheck.py, c/levelrun_sprites.c |
| draw_rope | $80A7F7 | 98/98 | tools/ccheck.py, c/levelrun_sprites.c |
| reset_registers | $80A8B7 | 2/2 | tools/ccheck.py, c/kernel.c |
| clear_vram | $80A8C2 | 14/14 | tools/ccheck.py, c/frames_kernel.c |
| clear_upper_memory | $80A920 | 18/18 | tools/ccheck.py, c/frames_kernel.c |
| set_up_oam_dma | $80A94D | 11/11 | tools/ccheck.py, c/frames_kernel.c |
| nmi | $80A976 | 1/1 | tools/ccheck.py, c/frames_kernel.c |
| nmi_while_logic_runs | $80A98E | 9/9 | tools/ccheck.py, c/frames_kernel.c |
| start_white | $80A9A0 | 27/27 | tools/ccheck.py, c/levelrun_light.c |
| turn_grey | $80A9ED | 47/47 | tools/ccheck.py, c/levelrun_light.c |
| start_snow_colours | $80AA50 | 72/72 | tools/ccheck.py, c/levelrun_light.c |
| turn_white | $80AB07 | 24/24 | tools/ccheck.py, c/levelrun_light.c |
| turn_dark_grey | $80AB48 | 47/47 | tools/ccheck.py, c/levelrun_light.c |
| turn_dark | $80ABA0 | 24/24 | tools/ccheck.py, c/levelrun_light.c |
| turn_back | $80ABDD | 5/5 | tools/ccheck.py, c/levelrun_light.c |
| load_goals | $80ABE8 | 21/21 | tools/ccheck.py, c/levelrun_light.c |
| turn_storm | $80AC19 | 57/57 | tools/ccheck.py, c/levelrun_light.c |
| prepare_night | $80AC99 | 116/116 | tools/ccheck.py, c/levelrun_light.c |
| prepare_evening | $80ADB0 | 169/169 | tools/ccheck.py, c/levelrun_light.c |
| begin_evening | $80AF3D | 14/14 | tools/ccheck.py, c/levelrun_light.c |
| begin_storm | $80AF61 | 14/14 | tools/ccheck.py, c/levelrun_light.c |
| run_fade | $80AF85 | 27/27 | tools/ccheck.py, c/kernel.c |
| fade_and_weather | $80AFC8 | 8/8 | tools/ccheck.py, c/levelrun_light.c |
| fade_with_weather | $80AFDD | 26/26 | tools/ccheck.py, c/levelrun_light.c |
| run_weather | $80B01F | 183/183 | tools/ccheck.py, c/levelrun_light.c |
| send_lamp | $80B1D1 | 31/31 | tools/ccheck.py, c/levelrun_vblank.c |
| send_lantern | $80B21D | 153/153 | tools/ccheck.py, c/levelrun_vblank.c |
| send_darkness | $80B38C | 9/9 | tools/ccheck.py, c/levelrun_vblank.c |
| send_light_in_dark | $80B3A2 | 30/30 | tools/ccheck.py, c/levelrun_vblank.c |
| place_light | $80B3EE | 82/82 | tools/ccheck.py, c/levelrun_vblank.c |
| send_mist | $80B4A7 | 23/23 | tools/ccheck.py, c/levelrun_vblank.c |
| run_mist | $80B4E1 | 293/293 | tools/ccheck.py, c/levelrun_light.c |
| send_light_colours | $80B760 | 26/26 | tools/ccheck.py, c/screens_levels.c |
| flicker_lights | $80B79F | 126/128 | tools/ccheck.py, c/screens_levels.c |
| sway | $80B8A8 | 186/186 | tools/ccheck.py, c/screens_levels.c |
| reset_players | $80BA43 | 5/5 | tools/ccheck.py, c/screens.c |
| logo_screen | $80BA4E | 212/212 | tools/ccheck.py, c/frames_logo.c |
| logo_frame | $80BC9E | 465/469 | tools/ccheck.py, c/frames_logo.c |
| draw_mode7_map | $80C0D7 | 34/34 | tools/ccheck.py, c/screens.c |
| check_pads_plugged_in | $80C11B | 39/41 | tools/ccheck.py, c/kernel.c |
| read_pads_screens | $80C180 | 46/46 | tools/ccheck.py, c/kernel.c |
| merge_pads | $80C1F8 | 7/7 | tools/ccheck.py, c/frames_kernel.c |
| clear_tile_map | $80C226 | 14/14 | tools/ccheck.py, c/screens.c |
| step_random | $80C25B | 19/19 | tools/ccheck.py, c/screens.c |
| upload_common_sounds_once | $80C27B | 5/5 | tools/ccheck.py, c/screens.c |
| keep_goal_inside | $80C288 | 11/11 | tools/ccheck.py, c/screens_levels.c |
| follow_kong_vertical | $80C2A5 | 10/10 | tools/ccheck.py, c/screens_levels.c |
| move_camera | $80C2BF | 11/11 | tools/ccheck.py, c/screens_levels.c |
| move_camera_x | $80C2DE | 24/24 | tools/ccheck.py, c/screens_levels.c |
| change_y_speed | $80C31F | 64/64 | tools/ccheck.py, c/screens_levels.c |
| limit_backward | $80C3B7 | 12/12 | tools/ccheck.py, c/screens_levels.c |
| limit_forward | $80C3D2 | 12/12 | tools/ccheck.py, c/screens_levels.c |
| kong_x_goal | $80C3ED | 13/13 | tools/ccheck.py, c/screens_levels.c |
| kong_y_goal | $80C40A | 16/16 | tools/ccheck.py, c/screens_levels.c |
| follow_kong_ahead | $80C42D | 15/15 | tools/ccheck.py, c/screens_levels.c |
| kong_x_goal_ahead | $80C456 | 17/17 | tools/ccheck.py, c/screens_levels.c |
| kong_y_goal_low | $80C47C | 24/24 | tools/ccheck.py, c/screens_levels.c |
| start_vertical_camera | $80C4B3 | 67/67 | tools/ccheck.py, c/screens_levels.c |
| screen_off | $80C904 | 12/12 | tools/ccheck.py, c/kernel.c |
| build_sprites | $80C91E | 23/23 | tools/ccheck.py, c/screens.c |
| intro_screen | $80C963 | 247/247 | tools/ccheck.py, c/frames_intro.c |
| prepare_oam_dma | $80CC47 | 11/11 | tools/ccheck.py, c/screens.c |
| intro_frame | $80CC69 | 261/266 | tools/ccheck.py, c/frames_intro.c |
| run_actors | $80CEE0 | 14/14 | tools/ccheck.py, c/screens.c |
| actor_walk_away | $80CF20 | 31/31 | tools/ccheck.py, c/screens.c |
| actor_drift | $80CF69 | 3/3 | tools/ccheck.py, c/screens.c |
| actor_swing_animated | $80CF71 | 17/17 | tools/ccheck.py, c/screens.c |
| actor_jump_aboard | $80CF9A | 27/27 | tools/ccheck.py, c/screens.c |
| move_x | $80CFE2 | 23/23 | tools/ccheck.py, c/screens.c |
| actor_swing | $80D011 | 16/16 | tools/ccheck.py, c/screens.c |
| move_y_to | $80D036 | 51/51 | tools/ccheck.py, c/screens.c |
| move_y | $80D0A0 | 26/26 | tools/ccheck.py, c/screens.c |
| move_x_to | $80D0D4 | 50/50 | tools/ccheck.py, c/screens.c |
| actor_fall_sideways | $80D40A | 11/11 | tools/ccheck.py, c/screens.c |
| actor_fall_as_first | $80D426 | 11/11 | tools/ccheck.py, c/screens.c |
| actor_fall | $80D442 | 7/7 | tools/ccheck.py, c/screens.c |
| actor_fall_again | $80D454 | 7/7 | tools/ccheck.py, c/screens.c |
| actor_stand | $80D466 | 2/2 | tools/ccheck.py, c/screens.c |
| actor_nobody | $80D46B | 1/1 | tools/ccheck.py, c/screens.c |
| actor_nothing | $80D46C | 1/1 | tools/ccheck.py, c/screens.c |
| actor_above_first | $80D46D | 5/5 | tools/ccheck.py, c/screens.c |
| waving_title_screen | $80D478 | 94/94 | tools/ccheck.py, c/frames_title.c |
| waving_title_frame | $80DA98 | 63/65 | tools/ccheck.py, c/frames_title.c |
| turn_picture_over | $80DB38 | 99/99 | tools/ccheck.py, c/screens_draw.c |
| run_wave_in | $80DC47 | 57/57 | tools/ccheck.py, c/screens_draw.c |
| run_wave_out | $80DCB7 | 60/60 | tools/ccheck.py, c/screens_draw.c |
| game_over_screen | $80DE2E | 42/42 | tools/ccheck.py, c/frames_menu.c |
| game_over_frame | $80DEAC | 47/49 | tools/ccheck.py, c/frames_menu.c |
| player_choice_screen | $80DF31 | 84/84 | tools/ccheck.py, c/frames_menu.c |
| player_choice_frame | $80E047 | 82/84 | tools/ccheck.py, c/frames_menu.c |
| overview_map | $80E12B | 6/6 | tools/ccheck.py, c/frames_map.c |
| map_of_place | $80E1BE | 440/451 | tools/ccheck.py, c/frames_map.c |
| find_free_actor | $80E65B | 9/10 | tools/ccheck.py, c/screens_draw.c |
| map_frame | $80E677 | 226/228 | tools/ccheck.py, c/frames_map.c |
| clear_text_lines | $80E8C1 | 14/14 | tools/ccheck.py, c/screens_draw.c |
| draw_text | $80E8E6 | 60/60 | tools/ccheck.py, c/screens_draw.c |
| wrong_console_screen | $80E999 | 9/9 | tools/ccheck.py, c/frames_menu.c |
| wrong_cartridge_screen | $80E9D1 | 38/38 | tools/ccheck.py, c/frames_menu.c |
| warning_frame | $80EA43 | 7/9 | tools/ccheck.py, c/frames_menu.c |
| cranky_screen | $80EA57 | 236/300 | tools/ccheck.py, c/frames_houses.c |
| place_kongs | $80ED7E | 36/40 | tools/ccheck.py, c/screens_draw.c |
| set_up_house | $80EDEF | 37/37 | tools/ccheck.py, c/screens_draw.c |
| cranky_frame | $80EE54 | 133/136 | tools/ccheck.py, c/frames_houses.c |
| candy_screen | $80EF8D | 111/123 | tools/ccheck.py, c/frames_houses.c |
| candy_frame | $80F0F3 | 119/121 | tools/ccheck.py, c/frames_houses.c |
| copyright_screen | $80F228 | 39/39 | tools/ccheck.py, c/frames_title.c |
| copyright_frame | $80F29C | 36/38 | tools/ccheck.py, c/frames_title.c |
| title_screen | $80F302 | 46/46 | tools/ccheck.py, c/frames_title.c |
| title_frame | $80F387 | 28/30 | tools/ccheck.py, c/frames_title.c |
| funky_screen | $80F3D4 | 126/155 | tools/ccheck.py, c/frames_houses.c |
| funky_frame | $80F592 | 115/117 | tools/ccheck.py, c/frames_houses.c |
| game_choice_screen | $80F6BF | 118/118 | tools/ccheck.py, c/frames_choice.c |
| game_choice_frame | $80F848 | 351/355 | tools/ccheck.py, c/frames_choice.c |
| language_screen | $80FB8F | 47/49 | tools/ccheck.py, c/frames_menu.c |
| language_frame | $80FBFB | 51/57 | tools/ccheck.py, c/frames_menu.c |
| draw_saved_game | $80FC8D | 101/101 | tools/ccheck.py, c/screens_draw.c |
| draw_time_and_percent | $80FD71 | 62/62 | tools/ccheck.py, c/screens_draw.c |
| divide | $80FE0C | 7/7 | tools/ccheck.py, c/screens_draw.c |
| draw_big_digit | $80FE19 | 30/30 | tools/ccheck.py, c/screens_draw.c |
| ground_below_object | $818000 | 1/1 | tools/ccheck.py, c/ground.c |
| ground_below | $818003 | 5/5 | tools/ccheck.py, c/ground.c |
| fetch_map_column | $818705 | 131/131 | tools/ccheck.py, c/ground_map.c |
| send_map_column | $81883F | 44/44 | tools/ccheck.py, c/ground_map.c |
| send_map_column_2 | $8188A8 | 43/43 | tools/ccheck.py, c/ground_map.c |
| fetch_map_row | $81890E | 128/128 | tools/ccheck.py, c/ground_map.c |
| send_map_row | $818A6F | 49/49 | tools/ccheck.py, c/ground_map.c |
| send_map_row_2 | $818AE9 | 48/48 | tools/ccheck.py, c/ground_map.c |
| fetch_map | $818B60 | 3/3 | tools/ccheck.py, c/ground_map.c |
| fetch_map_both_layers | $818B6B | 15/15 | tools/ccheck.py, c/ground_map.c |
| choose_level_map | $818C66 | 35/35 | tools/ccheck.py, c/ground_map.c |
| send_queued_tiles | $818CB0 | 23/23 | tools/ccheck.py, c/ground_map.c |
| fetch_wide_map | $818CE7 | 2/2 | tools/ccheck.py, c/ground_map.c |
| fetch_wide_map_row | $818CEF | 177/177 | tools/ccheck.py, c/ground_map.c |
| fetch_wide_map_column | $818DFA | 162/162 | tools/ccheck.py, c/ground_map.c |
| follow_weather | $818F0E | 143/143 | tools/ccheck.py, c/ground_colours.c |
| step_snow_colours | $81927E | 93/93 | tools/ccheck.py, c/ground_colours.c |
| place_fire_light_far | $819370 | 2/2 | tools/ccheck.py, c/ground_effects.c |
| place_fire_light | $819374 | 136/136 | tools/ccheck.py, c/ground_effects.c |
| run_water | $819489 | 358/358 | tools/ccheck.py, c/ground_effects.c |
| begin_water | $8197DD | 44/44 | tools/ccheck.py, c/ground_effects.c |
| sprite_colours_negative | $8198B9 | 12/12 | tools/ccheck.py, c/ground_colours.c |
| sprite_colours_evening | $8198D8 | 40/40 | tools/ccheck.py, c/ground_colours.c |
| sprite_colours_dim | $81992F | 63/63 | tools/ccheck.py, c/ground_colours.c |
| copy_colours_from | $8199A9 | 7/7 | tools/ccheck.py, c/ground_colours.c |
| set_bright_colours | $8199B9 | 21/21 | tools/ccheck.py, c/ground_colours.c |
| sprite_colours_dark | $819A07 | 52/52 | tools/ccheck.py, c/ground_colours.c |
| sprite_colours_mist | $819A72 | 63/63 | tools/ccheck.py, c/ground_colours.c |
| begin_light | $819AF2 | 48/48 | tools/ccheck.py, c/ground_effects.c |
| begin_mist | $81CBE1 | 32/32 | tools/ccheck.py, c/ground_effects.c |
| set_zoom | $81CC34 | 20/20 | tools/ccheck.py, c/ground_effects.c |
| make_matrix | $81CC64 | 32/32 | tools/ccheck.py, c/ground_effects.c |
| run_sparks | $81CDED | 89/89 | tools/ccheck.py, c/ground_effects.c |
| jungle_colours_to_palette_far | $81CF9F | 2/2 | tools/ccheck.py, c/ground_colours.c |
| jungle_colours_to_palette | $81CFA3 | 26/26 | tools/ccheck.py, c/ground_colours.c |
| jungle_colours_to_sky_far | $81CFDF | 2/2 | tools/ccheck.py, c/ground_colours.c |
| jungle_colours_to_sky | $81CFE3 | 56/56 | tools/ccheck.py, c/ground_colours.c |
| begin_night | $81D06A | 51/51 | tools/ccheck.py, c/ground_colours.c |
| light_on_kongs | $81D0CE | 5/5 | tools/ccheck.py, c/ground_colours.c |
| light_on_kong | $81D0DB | 18/18 | tools/ccheck.py, c/ground_colours.c |
| begin_parade | $81D302 | 2/2 | tools/ccheck.py, c/ground_cast.c |
| show_cast_name | $81D30C | 2/2 | tools/ccheck.py, c/ground_cast.c |
| show_false_credits | $81D311 | 5/5 | tools/ccheck.py, c/ground_cast.c |
| director_begins | $81D471 | 35/35 | tools/ccheck.py, c/ground_cast.c |
| send_in | $81D4CE | 102/102 | tools/ccheck.py, c/ground_cast.c |
| wait_for_credits | $81D5AD | 20/20 | tools/ccheck.py, c/ground_cast.c |
| wait_for_end_of_credits | $81D5EA | 3/10 | tools/ccheck.py, c/ground_cast.c |
| cross_to_left | $81D605 | 11/11 | tools/ccheck.py, c/ground_cast.c |
| cross | $81D623 | 10/10 | tools/ccheck.py, c/ground_cast.c |
| cross_as_first | $81D63C | 11/11 | tools/ccheck.py, c/ground_cast.c |
| cross_without_name | $81D657 | 6/6 | tools/ccheck.py, c/ground_cast.c |
| cross_as_last | $81D665 | 10/10 | tools/ccheck.py, c/ground_cast.c |
| come_and_stop | $81D692 | 21/21 | tools/ccheck.py, c/ground_cast.c |
| stand_and_go_back | $81D6C7 | 34/34 | tools/ccheck.py, c/ground_cast.c |
| run_to_left | $81D6EC | 5/5 | tools/ccheck.py, c/ground_cast.c |
| run_as_first | $81D6FB | 5/5 | tools/ccheck.py, c/ground_cast.c |
| run_without_name | $81D70A | 5/5 | tools/ccheck.py, c/ground_cast.c |
| run_as_last | $81D719 | 5/5 | tools/ccheck.py, c/ground_cast.c |
| first_of_pair | $81D728 | 4/4 | tools/ccheck.py, c/ground_cast.c |
| second_of_pair | $81D810 | 4/4 | tools/ccheck.py, c/ground_cast.c |
| start_script_of_new | $81D8BA | 9/9 | tools/ccheck.py, c/ground_cast.c |
| start_cast_script | $81D8CB | 11/11 | tools/ccheck.py, c/ground_cast.c |
| step_cast_script | $81D8E4 | 42/46 | tools/ccheck.py, c/ground_cast.c |
| walk_off | $81E889 | 8/8 | tools/ccheck.py, c/ground_cast.c |
| go_off_left | $81EACD | 5/5 | tools/ccheck.py, c/ground_cast.c |
| wait_in_scene | $81EBC3 | 2/2 | tools/ccheck.py, c/ground_cast.c |
| second_one_answers | $81ED9F | 4/4 | tools/ccheck.py, c/ground_cast.c |
| go_off_right | $81EDAC | 4/4 | tools/ccheck.py, c/ground_cast.c |
| look_back | $81EEA8 | 4/4 | tools/ccheck.py, c/ground_cast.c |
| upload_sound_loader | $8AB0ED | 32/32 | tools/ccheck.py, c/sound.c |
| upload_sound_driver | $8AB133 | 21/21 | tools/ccheck.py, c/sound.c |
| send_sound_command | $8AB1AF | 14/14 | tools/ccheck.py, c/sound.c |
| upload_song | $8AB1CB | 34/34 | tools/ccheck.py, c/sound.c |
| upload_common_samples | $8AB3F6 | 14/14 | tools/ccheck.py, c/sound.c |
| upload_song_samples | $8AB414 | 10/10 | tools/ccheck.py, c/sound.c |
| upload_first_samples | $8AB429 | 8/8 | tools/ccheck.py, c/sound.c |
| upload_further_samples | $8AB43C | 86/86 | tools/ccheck.py, c/sound.c |
| send_block_with_head | $8AB4EB | 15/15 | tools/ccheck.py, c/sound.c |
| send_block | $8AB504 | 28/28 | tools/ccheck.py, c/sound.c |
| make_without_tiles | $B58000 | 9/9 | tools/ccheck.py, c/objects_make.c |
| make_quiet_without_tiles | $B5801C | 7/7 | tools/ccheck.py, c/objects_make.c |
| make_quiet | $B5802F | 4/4 | tools/ccheck.py, c/objects_make.c |
| make_small | $B58037 | 4/4 | tools/ccheck.py, c/objects_make.c |
| make_large | $B58041 | 4/4 | tools/ccheck.py, c/objects_make.c |
| make_touchable | $B5804C | 6/6 | tools/ccheck.py, c/objects_make.c |
| set_up_new | $B58052 | 8/8 | tools/ccheck.py, c/objects_make.c |
| run_object_script | $B5806E | 16/16 | tools/ccheck.py, c/objects_make.c |
| take_palette_of_slot_4 | $B58401 | 12/12 | tools/ccheck.py, c/objects_make.c |
| set_light_switch_near | $B5841F | 0/2 | tools/ccheck.py, c/objects_make.c |
| take_palette_by_level_1 | $B58436 | 0/24 | tools/ccheck.py, c/objects_make.c |
| take_palette | $B58461 | 7/7 | tools/ccheck.py, c/objects_make.c |
| take_palette_by_level_2 | $B58474 | 0/13 | tools/ccheck.py, c/objects_make.c |
| take_palette_by_level_3 | $B58494 | 11/13 | tools/ccheck.py, c/objects_make.c |
| fly_in | $B584B4 | 26/26 | tools/ccheck.py, c/objects_make.c |
| look_as_the_level_1 | $B584F5 | 21/29 | tools/ccheck.py, c/objects_make.c |
| look_as_the_level_2 | $B5854C | 11/11 | tools/ccheck.py, c/objects_make.c |
| on_slanted_rope | $B68000 | 93/93 | tools/ccheck.py, c/enemies1_thing.c |
| sixteenths | $B682B5 | 4/4 | tools/ccheck.py, c/enemies1_thing.c |
| type_45 | $B6836E | 5/5 | tools/ccheck.py, c/enemies1_shown.c |
| part_of_way | $B68599 | 19/19 | tools/ccheck.py, c/enemies1_shown.c |
| type_46 | $B685C0 | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| strong_one_takes_message | $B68613 | 74/74 | tools/ccheck.py, c/enemies1_walk.c |
| type_4f | $B686CD | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| beaten_4f | $B68705 | 20/20 | tools/ccheck.py, c/enemies1_walk.c |
| type_4d | $B68738 | 5/5 | tools/ccheck.py, c/enemies1_walk.c |
| beaten_4d | $B6876F | 19/19 | tools/ccheck.py, c/enemies1_walk.c |
| type_48 | $B6879F | 38/38 | tools/ccheck.py, c/enemies1_make.c |
| make_falling | $B687ED | 15/15 | tools/ccheck.py, c/enemies1_make.c |
| type_49 | $B69387 | 3/3 | tools/ccheck.py, c/enemies1_make.c |
| step_both_b6 | $B69392 | 40/40 | tools/ccheck.py, c/enemies1_make.c |
| type_4b | $B693EE | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| fly_look_at_kong | $B694F8 | 11/11 | tools/ccheck.py, c/enemies1_walk.c |
| swing | $B69513 | 17/17 | tools/ccheck.py, c/enemies1_walk.c |
| fly_command | $B6953A | 11/11 | tools/ccheck.py, c/enemies1_walk.c |
| throw_forward | $B695D1 | 12/12 | tools/ccheck.py, c/enemies1_walk.c |
| put_outside | $B695EE | 65/65 | tools/ccheck.py, c/enemies1_make.c |
| put_above_or_below | $B6967C | 47/47 | tools/ccheck.py, c/enemies1_make.c |
| be_solid | $B696D8 | 7/7 | tools/ccheck.py, c/enemies1_make.c |
| type_4c | $B696EC | 5/5 | tools/ccheck.py, c/enemies1_make.c |
| aim_flash | $B697F4 | 15/15 | tools/ccheck.py, c/enemies1_make.c |
| is_broken | $B69820 | 21/21 | tools/ccheck.py, c/enemies1_make.c |
| make_enemy_29 | $B69871 | 6/6 | tools/ccheck.py, c/enemies1_make.c |
| make_enemy_4d | $B69881 | 6/6 | tools/ccheck.py, c/enemies1_make.c |
| make_enemy_1a | $B69891 | 6/6 | tools/ccheck.py, c/enemies1_make.c |
| make_enemy_2f | $B698A1 | 6/6 | tools/ccheck.py, c/enemies1_make.c |
| send_enemy | $B698B1 | 22/22 | tools/ccheck.py, c/enemies1_make.c |
| place_enemy | $B698E1 | 19/19 | tools/ccheck.py, c/enemies1_make.c |
| type_4e | $B6990B | 51/51 | tools/ccheck.py, c/enemies1_make.c |
| type_36 | $B69990 | 52/52 | tools/ccheck.py, c/enemies1_make.c |
| type_3e | $B69A0A | 111/111 | tools/ccheck.py, c/enemies1_make.c |
| drift | $B69B16 | 21/21 | tools/ccheck.py, c/enemies1_make.c |
| type_50 | $B69B44 | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| drop_missile | $B69BBF | 17/17 | tools/ccheck.py, c/enemies1_walk.c |
| next_throw | $B69BE7 | 21/21 | tools/ccheck.py, c/enemies1_walk.c |
| type_51 | $B69C0E | 18/18 | tools/ccheck.py, c/enemies1_cart.c |
| get_in | $B69C87 | 19/19 | tools/ccheck.py, c/enemies1_cart.c |
| all_priority_2 | $B69E4E | 10/10 | tools/ccheck.py, c/enemies1_cart.c |
| set_priority_2 | $B69E63 | 6/6 | tools/ccheck.py, c/enemies1_cart.c |
| rolls_away | $B69E8A | 9/9 | tools/ccheck.py, c/enemies1_cart.c |
| rolling_sound | $B69F14 | 17/17 | tools/ccheck.py, c/enemies1_cart.c |
| second_gets_in | $B69F42 | 22/22 | tools/ccheck.py, c/enemies1_cart.c |
| sit_down | $B69F7B | 22/22 | tools/ccheck.py, c/enemies1_cart.c |
| begin_cart | $B69FB5 | 17/17 | tools/ccheck.py, c/enemies1_cart.c |
| stop_without_kong | $B69FE5 | 10/10 | tools/ccheck.py, c/enemies1_cart.c |
| look_for_rider | $B6A000 | 14/14 | tools/ccheck.py, c/enemies1_cart.c |
| sits | $B6A024 | 3/3 | tools/ccheck.py, c/enemies1_cart.c |
| place_riders | $B6A02B | 11/11 | tools/ccheck.py, c/enemies1_cart.c |
| place_second | $B6A047 | 29/29 | tools/ccheck.py, c/enemies1_cart.c |
| sign_extended | $B6A0CA | 6/6 | tools/ccheck.py, c/enemies1_cart.c |
| show_riders | $B6A0D7 | 11/11 | tools/ccheck.py, c/enemies1_cart.c |
| show_rider | $B6A0F0 | 29/29 | tools/ccheck.py, c/enemies1_cart.c |
| rider_picture | $B6A132 | 48/48 | tools/ccheck.py, c/enemies1_cart.c |
| kong_falls_in | $B6A1B9 | 11/11 | tools/ccheck.py, c/enemies1_cart.c |
| look_at_b | $B6A1D5 | 19/19 | tools/ccheck.py, c/enemies1_cart.c |
| cart_jumps | $B6A215 | 21/21 | tools/ccheck.py, c/enemies1_cart.c |
| jump_sound | $B6A24D | 3/3 | tools/ccheck.py, c/enemies1_cart.c |
| follow_ground | $B6A255 | 53/53 | tools/ccheck.py, c/enemies1_cart.c |
| tilt_step | $B6A2C4 | 16/16 | tools/ccheck.py, c/enemies1_cart.c |
| cart_picture | $B6A308 | 57/57 | tools/ccheck.py, c/enemies1_cart.c |
| cart_moves | $B6A39B | 143/143 | tools/ccheck.py, c/enemies1_cart.c |
| lands | $B6A52F | 28/28 | tools/ccheck.py, c/enemies1_cart.c |
| come_down | $B6A576 | 14/14 | tools/ccheck.py, c/enemies1_cart.c |
| make_spark | $B6A599 | 8/8 | tools/ccheck.py, c/enemies1_cart.c |
| place_spark | $B6A5AA | 44/44 | tools/ccheck.py, c/enemies1_cart.c |
| type_52 | $B6A653 | 8/8 | tools/ccheck.py, c/enemies1_cart.c |
| make_stranger | $B6A66C | 23/23 | tools/ccheck.py, c/enemies1_cart.c |
| breaks_cart | $B6A6A1 | 5/16 | tools/ccheck.py, c/enemies1_cart.c |
| may_get_in | $B6A6E5 | 13/13 | tools/ccheck.py, c/enemies1_cart.c |
| type_34 | $B6A702 | 5/5 | tools/ccheck.py, c/enemies1_shown.c |
| show_lives | $B6A816 | 25/25 | tools/ccheck.py, c/enemies1_shown.c |
| win_life | $B6A85D | 4/4 | tools/ccheck.py, c/enemies1_shown.c |
| take_life | $B6A868 | 7/7 | tools/ccheck.py, c/enemies1_shown.c |
| show_life_lost | $B6A87A | 10/10 | tools/ccheck.py, c/enemies1_shown.c |
| type_69 | $B6A892 | 5/5 | tools/ccheck.py, c/enemies1_shown.c |
| type_3f | $B6A93B | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| type_53 | $B6A94D | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| beaten_animation | $B6A9A4 | 11/11 | tools/ccheck.py, c/enemies1_walk.c |
| type_56 | $B6A9BD | 40/40 | tools/ccheck.py, c/enemies1_walk.c |
| type_57 | $B6AA30 | 7/7 | tools/ccheck.py, c/enemies1_fly.c |
| kong_has_passed | $B6AA97 | 21/21 | tools/ccheck.py, c/enemies1_fly.c |
| fly_path | $B6AAC9 | 107/110 | tools/ccheck.py, c/enemies1_fly.c |
| share_of_speed | $B6ABC3 | 53/53 | tools/ccheck.py, c/enemies1_fly.c |
| type_58 | $B6AC21 | 5/5 | tools/ccheck.py, c/enemies1_fly.c |
| lead_camera | $B6AD30 | 24/24 | tools/ccheck.py, c/enemies1_fly.c |
| remember_stood_on | $B6AE6A | 11/11 | tools/ccheck.py, c/enemies1_fly.c |
| give_speed | $B6AE84 | 24/24 | tools/ccheck.py, c/enemies1_fly.c |
| take_give_away | $B6AEC0 | 8/8 | tools/ccheck.py, c/enemies1_fly.c |
| platform_gives | $B6AED0 | 15/15 | tools/ccheck.py, c/enemies1_fly.c |
| begin_to_give | $B6AEF1 | 12/12 | tools/ccheck.py, c/enemies1_fly.c |
| left_behind | $B6AF2C | 11/11 | tools/ccheck.py, c/enemies1_fly.c |
| may_go_on | $B6AF46 | 28/28 | tools/ccheck.py, c/enemies1_fly.c |
| stand_and_carry | $B6AF8B | 12/12 | tools/ccheck.py, c/enemies1_fly.c |
| burn_fuel | $B6AFB6 | 65/70 | tools/ccheck.py, c/enemies1_fly.c |
| colour_of_lights | $B6B04F | 12/12 | tools/ccheck.py, c/enemies1_fly.c |
| type_5c | $B6B06E | 15/18 | tools/ccheck.py, c/enemies1_fly.c |
| type_59 | $B6B0A1 | 3/3 | tools/ccheck.py, c/enemies1_fly.c |
| queue_palettes | $B6B0AC | 34/34 | tools/ccheck.py, c/enemies1_colour.c |
| let_palettes_go | $B6B0EA | 12/12 | tools/ccheck.py, c/enemies1_colour.c |
| hold_palettes | $B6B102 | 18/18 | tools/ccheck.py, c/enemies1_colour.c |
| hold_and_split_palettes | $B6B127 | 31/31 | tools/ccheck.py, c/enemies1_colour.c |
| split_palette | $B6B162 | 156/156 | tools/ccheck.py, c/enemies1_colour.c |
| hold_and_compare_palettes | $B6B33E | 44/44 | tools/ccheck.py, c/enemies1_colour.c |
| compare_palette | $B6B397 | 936/936 | tools/ccheck.py, c/enemies1_colour.c |
| type_5a | $B6BA50 | 14/14 | tools/ccheck.py, c/enemies1_thing.c |
| swing_picture | $B6BA71 | 18/18 | tools/ccheck.py, c/enemies1_thing.c |
| type_0e | $B6BAB1 | 6/6 | tools/ccheck.py, c/enemies1_walk.c |
| throw_from_list | $B6BB2A | 29/29 | tools/ccheck.py, c/enemies1_walk.c |
| in_open_pipe | $B6BB67 | 46/46 | tools/ccheck.py, c/enemies1_thing.c |
| type_5d | $B6BBF9 | 10/10 | tools/ccheck.py, c/enemies1_thing.c |
| watch_passage | $B6BC13 | 45/45 | tools/ccheck.py, c/enemies1_thing.c |
| type_5e | $B6BC78 | 5/5 | tools/ccheck.py, c/enemies1_thing.c |
| thing_falls | $B6BD04 | 10/10 | tools/ccheck.py, c/enemies1_thing.c |
| type_5f | $B6BD1B | 15/15 | tools/ccheck.py, c/enemies1_thing.c |
| type_60 | $B6BD3D | 1/1 | tools/ccheck.py, c/enemies1_thing.c |
| type_61 | $B6BD56 | 5/5 | tools/ccheck.py, c/enemies1_thing.c |
| shooter_command | $B6BD9C | 10/10 | tools/ccheck.py, c/enemies1_thing.c |
| animation_with_speed | $B6BE47 | 9/9 | tools/ccheck.py, c/enemies1_thing.c |
| type_64 | $B6BE58 | 10/10 | tools/ccheck.py, c/enemies1_thing.c |
| gone_as_second | $B6BF96 | 16/16 | tools/ccheck.py, c/enemies1_thing.c |
| flicker | $B6BFB6 | 19/19 | tools/ccheck.py, c/enemies1_thing.c |
| type_63 | $B6BFF2 | 5/5 | tools/ccheck.py, c/enemies1_thing.c |
| lamp_picture | $B6C06F | 39/39 | tools/ccheck.py, c/enemies1_thing.c |
| type_65 | $B6C0D6 | 32/32 | tools/ccheck.py, c/enemies2_walk.c |
| put_on_picture | $B6C128 | 28/28 | tools/ccheck.py, c/enemies1_shown.c |
| type_43 | $B6C15D | 99/99 | tools/ccheck.py, c/enemies2_walk.c |
| type_2a | $B6C242 | 12/12 | tools/ccheck.py, c/enemies2_walk.c |
| type_68 | $B6C263 | 6/6 | tools/ccheck.py, c/enemies2_walk.c |
| type_25 | $B6C2C9 | 6/6 | tools/ccheck.py, c/enemies2_walk.c |
| type_28 | $B6C304 | 6/6 | tools/ccheck.py, c/enemies2_walk.c |
| drum_is_hit | $B6C391 | 6/22 | tools/ccheck.py, c/enemies2_walk.c |
| step_flame_list | $B6C3C5 | 24/24 | tools/ccheck.py, c/enemies2_help.c |
| type_6b | $B6C3F1 | 23/27 | tools/ccheck.py, c/enemies2_ways.c |
| swim_out | $B6C438 | 12/12 | tools/ccheck.py, c/enemies2_ways.c |
| type_6a | $B6C455 | 58/59 | tools/ccheck.py, c/enemies2_ways.c |
| walk_out | $B6C4E2 | 12/12 | tools/ccheck.py, c/enemies2_ways.c |
| type_14 | $B6C4FF | 6/6 | tools/ccheck.py, c/enemies2_ways.c |
| set_ways | $B6C5A3 | 9/9 | tools/ccheck.py, c/enemies2_ways.c |
| walks_away | $B6C644 | 15/15 | tools/ccheck.py, c/enemies2_ways.c |
| break_wall | $B6C691 | 15/15 | tools/ccheck.py, c/enemies2_ways.c |
| type_6c | $B6C718 | 5/5 | tools/ccheck.py, c/enemies2_bonus.c |
| place_in_row | $B6C87B | 0/42 | tools/ccheck.py, c/enemies2_bonus.c |
| make_card | $B6C93B | 35/35 | tools/ccheck.py, c/enemies2_bonus.c |
| let_palette_go | $B6CA65 | 11/11 | tools/ccheck.py, c/enemies2_bonus.c |
| help_single_kong | $B6CA79 | 14/14 | tools/ccheck.py, c/enemies2_bonus.c |
| compare_with_last | $B6CAF8 | 4/10 | tools/ccheck.py, c/enemies2_bonus.c |
| compare_with_place | $B6CB42 | 6/13 | tools/ccheck.py, c/enemies2_bonus.c |
| game_won | $B6CCF6 | 30/54 | tools/ccheck.py, c/enemies2_bonus.c |
| remove_member | $B6CD81 | 10/12 | tools/ccheck.py, c/enemies2_bonus.c |
| make_real_prize | $B6CD99 | 0/11 | tools/ccheck.py, c/enemies2_bonus.c |
| game_lost | $B6CDB5 | 0/14 | tools/ccheck.py, c/enemies2_bonus.c |
| smoke_member | $B6CDDC | 0/14 | tools/ccheck.py, c/enemies2_bonus.c |
| smoke_alone | $B6CE31 | 0/8 | tools/ccheck.py, c/enemies2_bonus.c |
| give_prize | $B6D00E | 0/27 | tools/ccheck.py, c/enemies2_bonus.c |
| is_gone | $B6D0F9 | 8/8 | tools/ccheck.py, c/enemies2_bonus.c |
| show_arrival | $B6D107 | 11/11 | tools/ccheck.py, c/enemies2_bonus.c |
| darken | $B6D210 | 13/13 | tools/ccheck.py, c/enemies2_bonus.c |
| other_palette | $B6D22A | 21/21 | tools/ccheck.py, c/enemies2_prize.c |
| make_boss | $B6D25D | 7/7 | tools/ccheck.py, c/enemies2_bonus.c |
| make_member_1 | $B6D26B | 9/9 | tools/ccheck.py, c/enemies2_bonus.c |
| make_member_2 | $B6D27E | 9/9 | tools/ccheck.py, c/enemies2_bonus.c |
| make_member_3 | $B6D291 | 9/9 | tools/ccheck.py, c/enemies2_bonus.c |
| make_member_4 | $B6D2A4 | 0/9 | tools/ccheck.py, c/enemies2_bonus.c |
| make_member_5 | $B6D2B7 | 0/9 | tools/ccheck.py, c/enemies2_bonus.c |
| type_6d | $B6D2CA | 5/5 | tools/ccheck.py, c/enemies2_prize.c |
| sound_of_prize | $B6D394 | 0/11 | tools/ccheck.py, c/enemies2_prize.c |
| show_prize | $B6D496 | 28/30 | tools/ccheck.py, c/enemies2_prize.c |
| type_6e | $B6D4D8 | 5/5 | tools/ccheck.py, c/enemies2_prize.c |
| pull_x | $B6D711 | 16/16 | tools/ccheck.py, c/enemies2_prize.c |
| pull_y | $B6D731 | 16/16 | tools/ccheck.py, c/enemies2_prize.c |
| card_is_touched | $B6D797 | 10/14 | tools/ccheck.py, c/enemies2_prize.c |
| animate_card | $B6D7B9 | 5/5 | tools/ccheck.py, c/enemies2_prize.c |
| obey | $B6D7C5 | 11/11 | tools/ccheck.py, c/enemies2_prize.c |
| change_radius | $B6D887 | 11/17 | tools/ccheck.py, c/enemies2_prize.c |
| flicker_card | $B6D8B0 | 8/32 | tools/ccheck.py, c/enemies2_prize.c |
| show_card | $B6D902 | 5/5 | tools/ccheck.py, c/enemies2_prize.c |
| sparkle | $B6D90E | 8/29 | tools/ccheck.py, c/enemies2_prize.c |
| type_70 | $B6D957 | 5/5 | tools/ccheck.py, c/enemies2_boss.c |
| blink_ends | $B6DA5B | 20/20 | tools/ccheck.py, c/enemies2_boss.c |
| turn_at_border | $B6DA88 | 24/24 | tools/ccheck.py, c/enemies2_boss.c |
| throw_prize | $B6DAC2 | 21/21 | tools/ccheck.py, c/enemies2_boss.c |
| walk_faster | $B6DAFD | 21/21 | tools/ccheck.py, c/enemies2_boss.c |
| beaver_touch | $B6DB6B | 65/65 | tools/ccheck.py, c/enemies2_boss.c |
| turn_by_speed | $B6DC1C | 9/9 | tools/ccheck.py, c/enemies2_boss.c |
| let_enemy_out | $B6DE47 | 32/32 | tools/ccheck.py, c/enemies2_boss.c |
| bee_touch | $B6DF3A | 55/64 | tools/ccheck.py, c/enemies2_fly.c |
| turn_to_kong | $B6E13E | 16/16 | tools/ccheck.py, c/enemies2_fly.c |
| hum | $B6E168 | 12/12 | tools/ccheck.py, c/enemies2_fly.c |
| fly_smoothly | $B6E186 | 1/1 | tools/ccheck.py, c/enemies2_fly.c |
| fly_by_number | $B6E189 | 3/3 | tools/ccheck.py, c/enemies2_fly.c |
| stay_in_arena | $B6E194 | 30/30 | tools/ccheck.py, c/enemies2_boss.c |
| swing_height | $B6E1D8 | 11/11 | tools/ccheck.py, c/enemies2_fly.c |
| hit_from_right | $B6E1F4 | 9/9 | tools/ccheck.py, c/enemies2_fly.c |
| arrive_x | $B6E20A | 18/18 | tools/ccheck.py, c/enemies2_fly.c |
| next_goal_x | $B6E237 | 26/26 | tools/ccheck.py, c/enemies2_fly.c |
| arrive_y | $B6E276 | 15/15 | tools/ccheck.py, c/enemies2_fly.c |
| next_goal_y | $B6E29A | 27/27 | tools/ccheck.py, c/enemies2_fly.c |
| fade_colours | $B6E2DC | 10/10 | tools/ccheck.py, c/enemies2_fly.c |
| bird_appears | $B6E32B | 53/53 | tools/ccheck.py, c/enemies2_fly.c |
| bird_touch | $B6E4D2 | 64/91 | tools/ccheck.py, c/enemies2_fly.c |
| hover_and_slow_down | $B6E5C0 | 2/2 | tools/ccheck.py, c/enemies2_fly.c |
| hover | $B6E5C7 | 55/55 | tools/ccheck.py, c/enemies2_fly.c |
| throw_nut | $B6E652 | 17/17 | tools/ccheck.py, c/enemies2_fly.c |
| aim_nut | $B6E67D | 50/50 | tools/ccheck.py, c/enemies2_fly.c |
| sort_new_one | $B6E7AA | 31/31 | tools/ccheck.py, c/enemies2_fly.c |
| make_reward | $B6E7EB | 15/15 | tools/ccheck.py, c/enemies2_bonus.c |
| pull_back | $B6F021 | 11/11 | tools/ccheck.py, c/enemies2_king.c |
| come_to_goal | $B6F03B | 5/5 | tools/ccheck.py, c/enemies2_king.c |
| passes_goal | $B6F047 | 12/12 | tools/ccheck.py, c/enemies2_king.c |
| type_6f | $B6F375 | 5/5 | tools/ccheck.py, c/enemies2_ways.c |
| break_from_behind | $B6F3D4 | 27/27 | tools/ccheck.py, c/enemies2_ways.c |
| shoot_kong_far | $B6F428 | 0/2 | tools/ccheck.py, c/enemies2_help.c |
| shoot_kong | $B6F42C | 36/46 | tools/ccheck.py, c/enemies2_help.c |
| animate_kong_fast | $B6F4A0 | 16/16 | tools/ccheck.py, c/enemies2_help.c |
| type_71 | $B6F4BE | 5/5 | tools/ccheck.py, c/enemies2_walk.c |
| hurt_and_sway | $B6F4F4 | 8/8 | tools/ccheck.py, c/enemies2_walk.c |
| kong_has_come | $B6F584 | 21/21 | tools/ccheck.py, c/enemies2_walk.c |
| type_0d | $B6F5B6 | 5/5 | tools/ccheck.py, c/enemies2_walk.c |
| flap | $B6F608 | 21/22 | tools/ccheck.py, c/enemies2_walk.c |
| aim_at_kong | $B6F635 | 25/32 | tools/ccheck.py, c/enemies2_walk.c |
| aim_x | $B6F678 | 26/27 | tools/ccheck.py, c/enemies2_walk.c |
| aim_y | $B6F6AA | 14/27 | tools/ccheck.py, c/enemies2_walk.c |
| type_4a | $B6F6DC | 5/5 | tools/ccheck.py, c/enemies2_ways.c |
| show_kongs | $B6F7B5 | 0/17 | tools/ccheck.py, c/enemies2_ways.c |
| show_animal | $B6F7DB | 0/13 | tools/ccheck.py, c/enemies2_ways.c |
| hide_kongs | $B6F7F6 | 0/37 | tools/ccheck.py, c/enemies2_ways.c |
| hide_animal | $B6F856 | 0/14 | tools/ccheck.py, c/enemies2_ways.c |
| type_72 | $B6F875 | 5/5 | tools/ccheck.py, c/enemies2_rooms.c |
| run_clock | $B6F965 | 13/13 | tools/ccheck.py, c/enemies2_rooms.c |
| second_over | $B6F984 | 26/26 | tools/ccheck.py, c/enemies2_rooms.c |
| leave_room | $B6F9C9 | 0/10 | tools/ccheck.py, c/enemies2_rooms.c |
| show_clock | $B6F9E3 | 32/32 | tools/ccheck.py, c/enemies2_rooms.c |
| show_bananas_owned | $B6FA2F | 0/17 | tools/ccheck.py, c/enemies2_rooms.c |
| type_76 | $B6FA6A | 5/5 | tools/ccheck.py, c/enemies2_rooms.c |
| sparkle_wide | $B6FB81 | 23/23 | tools/ccheck.py, c/enemies2_rooms.c |
| camera_to_kong | $B6FBBA | 25/25 | tools/ccheck.py, c/enemies2_boss.c |
| type_74 | $B6FBEC | 5/5 | tools/ccheck.py, c/enemies2_rooms.c |
| fall_to_ground | $B6FC39 | 10/10 | tools/ccheck.py, c/enemies2_rooms.c |
| place_beside_kong | $B6FC50 | 19/19 | tools/ccheck.py, c/enemies2_rooms.c |
| bounce | $B6FC7D | 18/18 | tools/ccheck.py, c/enemies2_rooms.c |
| stop_camera | $B6FCBA | 0/6 | tools/ccheck.py, c/enemies2_help.c |
| in_gap_of_rope | $B6FCCA | 17/17 | tools/ccheck.py, c/enemies2_help.c |
| in_range | $B6FCE4 | 10/10 | tools/ccheck.py, c/enemies2_help.c |
| put_barrel_ahead | $B6FCFA | 43/47 | tools/ccheck.py, c/enemies2_help.c |
| inside_ground | $B6FD5B | 24/24 | tools/ccheck.py, c/enemies2_help.c |
| shorten_way | $B6FD8A | 5/17 | tools/ccheck.py, c/enemies2_help.c |
| change_camera_speed | $B88000 | 31/31 | tools/ccheck.py, c/ground_zones.c |
| defeat_what_it_touches | $B88131 | 54/54 | tools/ccheck.py, c/ground_level.c |
| reload_kong_colours | $B881FE | 2/2 | tools/ccheck.py, c/ground_level.c |
| clear_effects | $B88263 | 21/21 | tools/ccheck.py, c/ground_level.c |
| what_is_hidden | $B88296 | 20/20 | tools/ccheck.py, c/ground_level.c |
| reset_registers_far | $B882CF | 55/55 | tools/ccheck.py, c/kernel.c |
| second_kong_enters | $B8835B | 23/23 | tools/ccheck.py, c/ground_level.c |
| clear_memory | $B88391 | 3/3 | tools/ccheck.py, c/ground_level.c |
| begin_new_game | $B883B8 | 30/30 | tools/ccheck.py, c/ground_level.c |
| restore_types | $B8840C | 11/11 | tools/ccheck.py, c/ground_level.c |
| place_new_at_start | $B88425 | 12/12 | tools/ccheck.py, c/ground_level.c |
| sort_by_layer | $B88477 | 31/31 | tools/ccheck.py, c/ground_sprites.c |
| go_on_from_level | $B884B6 | 154/154 | tools/ccheck.py, c/ground_level.c |
| mark_boss | $B8864D | 10/10 | tools/ccheck.py, c/ground_level.c |
| run_bubbles | $B8865F | 13/13 | tools/ccheck.py, c/ground_sprites.c |
| blow_bubbles | $B88733 | 45/45 | tools/ccheck.py, c/ground_sprites.c |
| draw_life_counter | $B8883B | 53/53 | tools/ccheck.py, c/ground_sprites.c |
| keep_language | $B892E2 | 17/17 | tools/ccheck.py, c/ground_save.c |
| find_language | $B8932D | 17/28 | tools/ccheck.py, c/ground_save.c |
| begin_contest | $B89371 | 10/10 | tools/ccheck.py, c/ground_save.c |
| change_player_on_map | $B89389 | 18/18 | tools/ccheck.py, c/ground_save.c |
| change_player | $B893B6 | 13/13 | tools/ccheck.py, c/ground_save.c |
| reload_game | $B89590 | 8/8 | tools/ccheck.py, c/ground_save.c |
| read_save | $B895A2 | 1/1 | tools/ccheck.py, c/ground_save.c |
| read_save_slot | $B895A3 | 6/6 | tools/ccheck.py, c/ground_save.c |
| continue_game | $B895E8 | 20/20 | tools/ccheck.py, c/ground_save.c |
| load_slot | $B89619 | 4/4 | tools/ccheck.py, c/ground_save.c |
| save_game | $B8966F | 4/4 | tools/ccheck.py, c/ground_save.c |
| restart_game | $B8974B | 0/10 | tools/ccheck.py, c/ground_level.c |
| save_chosen_game | $B89766 | 10/10 | tools/ccheck.py, c/ground_save.c |
| erase_game | $B89784 | 5/5 | tools/ccheck.py, c/ground_save.c |
| unpack_far | $B8982F | 2/2 | tools/ccheck.py, c/loader.c |
| unpack | $B89833 | 86/86 | tools/ccheck.py, c/loader.c |
| find_middle | $B898CA | 2/2 | tools/ccheck.py, c/ground_level.c |
| find_middle_y | $B8990D | 2/2 | tools/ccheck.py, c/ground_level.c |
| open_ways | $B89911 | 48/48 | tools/ccheck.py, c/ground_save.c |
| count_done | $B89A38 | 36/36 | tools/ccheck.py, c/ground_save.c |
| count_banana_digits | $B89A81 | 38/38 | tools/ccheck.py, c/ground_save.c |
| set_light_switch | $B89ACE | 25/25 | tools/ccheck.py, c/ground_level.c |
| forget_ways | $B89B0D | 51/51 | tools/ccheck.py, c/ground_save.c |
| level_is_complete | $B89E74 | 21/21 | tools/ccheck.py, c/ground_save.c |
| show_hex_number | $B89F9A | 2/2 | tools/ccheck.py, c/ground_names.c |
| show_place_name | $B8A02A | 137/137 | tools/ccheck.py, c/ground_names.c |
| find_zone | $B8A909 | 55/55 | tools/ccheck.py, c/ground_zones.c |
| keep_goal_in_zone | $B8A975 | 65/65 | tools/ccheck.py, c/ground_zones.c |
| run_bananas | $B8B62F | 14/14 | tools/ccheck.py, c/ground_bananas.c |
| draw_extras | $B8B655 | 31/31 | tools/ccheck.py, c/ground_sprites.c |
| begin_bananas | $B8B6AC | 253/253 | tools/ccheck.py, c/ground_bananas.c |
| find_first_group | $B8B8FB | 89/89 | tools/ccheck.py, c/ground_bananas.c |
| draw_all_bananas | $B8B9CB | 63/63 | tools/ccheck.py, c/ground_bananas.c |
| load_level_pictures | $B98000 | 8/8 | tools/ccheck.py, c/loader_level.c |
| set_level_effects | $B98010 | 4/4 | tools/ccheck.py, c/loader_level.c |
| play_level_song | $B98017 | 4/4 | tools/ccheck.py, c/loader_level.c |
| replace_level_71 | $B98766 | 9/9 | tools/ccheck.py, c/loader_level.c |
| load_song_samples_far | $B99023 | 2/2 | tools/ccheck.py, c/loader.c |
| load_song_samples | $B99027 | 7/7 | tools/ccheck.py, c/loader.c |
| play_song | $B99036 | 9/9 | tools/ccheck.py, c/loader.c |
| change_song | $B99049 | 11/11 | tools/ccheck.py, c/loader.c |
| stop_nmi | $B99061 | 5/5 | tools/ccheck.py, c/loader.c |
| load_common_tiles | $B9906B | 24/24 | tools/ccheck.py, c/loader_level.c |
| start_song | $B990CE | 9/9 | tools/ccheck.py, c/loader.c |
| stop_sound | $B990E7 | 11/11 | tools/ccheck.py, c/loader.c |
| draw_far_layer_0 | $B99412 | 33/33 | tools/ccheck.py, c/loader_level.c |
| copy_to_vram_far | $B999AD | 2/2 | tools/ccheck.py, c/loader.c |
| copy_to_vram | $B999B1 | 10/10 | tools/ccheck.py, c/loader.c |
| clear_tilemap | $B999CA | 15/15 | tools/ccheck.py, c/loader.c |
| load_palettes | $B999F1 | 17/17 | tools/ccheck.py, c/loader.c |
| load_registers | $B9A4DC | 29/29 | tools/ccheck.py, c/loader.c |
| load_tile_set | $B9A924 | 49/49 | tools/ccheck.py, c/loader.c |
| set_level_colour_maths | $B9AD17 | 39/39 | tools/ccheck.py, c/loader.c |
| place_numbered_box | $BBA4C8 | 8/8 | tools/ccheck.py, c/loader_box.c |
| place_picture_box | $BBA4D5 | 48/48 | tools/ccheck.py, c/loader_box.c |
| played_kong | $BBA564 | 8/8 | tools/ccheck.py, c/loader_box.c |
| touches_played_kong | $BBA574 | 15/15 | tools/ccheck.py, c/loader_box.c |
| touches_object | $BBA58D | 3/3 | tools/ccheck.py, c/loader_box.c |
| find_touching | $BBA594 | 72/72 | tools/ccheck.py, c/loader_box.c |
| touches_played_kong_boxes | $BBA623 | 22/22 | tools/ccheck.py, c/loader_box.c |
| touches_played_kong_box | $BBA64A | 15/15 | tools/ccheck.py, c/loader_box.c |
| touches_object_box | $BBA663 | 3/3 | tools/ccheck.py, c/loader_box.c |
| find_touching_box | $BBA66A | 67/67 | tools/ccheck.py, c/loader_box.c |
| box_address | $BBA6EF | 9/9 | tools/ccheck.py, c/loader_box.c |
| pictures_with_same_box | $BBA6FE | 18/18 | tools/ccheck.py, c/loader_box.c |
| tiles_of_picture | $BBA71D | 20/20 | tools/ccheck.py, c/loader_box.c |
| box_to_scratch | $BBA74D | 19/19 | tools/ccheck.py, c/loader_box.c |
| draw_sprite_at | $BBA772 | 109/109 | tools/ccheck.py, c/loader_sprite.c |
| draw_all_sprites | $BBA849 | 234/234 | tools/ccheck.py, c/loader_sprite.c |
| current_zone | $BCB051 | 11/11 | tools/ccheck.py, c/loader_map.c |
| level_borders | $BCB062 | 13/13 | tools/ccheck.py, c/loader_map.c |
| limit_camera_y | $BCB079 | 33/33 | tools/ccheck.py, c/loader_map.c |
| follow_zone | $BCB0C9 | 37/37 | tools/ccheck.py, c/loader_map.c |
| draw_corners | $BCB39E | 2/2 | tools/ccheck.py, c/loader_map.c |
| draw_corners_near | $BCB3A2 | 36/36 | tools/ccheck.py, c/loader_map.c |
| clear_level_memory | $BCB791 | 21/21 | tools/ccheck.py, c/loader.c |
| make_way_to_last_place | $BCB83A | 29/29 | tools/ccheck.py, c/loader_map.c |
| make_way_state_2 | $BCB874 | 6/6 | tools/ccheck.py, c/loader_map.c |
| make_way | $BCB882 | 74/74 | tools/ccheck.py, c/loader_map.c |
| mark_level | $BCB922 | 33/33 | tools/ccheck.py, c/loader_map.c |
| remember_entry | $BCB962 | 8/8 | tools/ccheck.py, c/loader_map.c |
| finish_level | $BCB973 | 20/20 | tools/ccheck.py, c/loader_map.c |
| remember_who_finished_far | $BCB9A9 | 2/2 | tools/ccheck.py, c/loader_map.c |
| remember_who_finished | $BCB9AD | 15/15 | tools/ccheck.py, c/loader_map.c |
| link_places_far | $BCB9D2 | 2/2 | tools/ccheck.py, c/loader_map.c |
| link_places | $BCB9D6 | 13/13 | tools/ccheck.py, c/loader_map.c |
| add_further_links | $BCBA4C | 20/20 | tools/ccheck.py, c/loader_map.c |
| level_of_room_far | $BCBABD | 2/2 | tools/ccheck.py, c/loader_map.c |
| level_of_room | $BCBAC1 | 4/4 | tools/ccheck.py, c/loader_map.c |
| keep_collected | $BCBBCA | 10/10 | tools/ccheck.py, c/loader_map.c |
| restore_collected | $BCBBDF | 50/50 | tools/ccheck.py, c/loader_map.c |
| mark_collected | $BCBC47 | 17/17 | tools/ccheck.py, c/loader_map.c |
| drop_if_far_32 | $BCBCA8 | 4/4 | tools/ccheck.py, c/loader_map.c |
| park_if_far | $BCBCB2 | 4/4 | tools/ccheck.py, c/loader_map.c |
| park_if_far_from_camera | $BCBCC1 | 4/4 | tools/ccheck.py, c/loader_map.c |
| park_if_far_32 | $BCBCC8 | 5/5 | tools/ccheck.py, c/loader_map.c |
| sine | $BCBD00 | 2/2 | tools/ccheck.py, c/loader_map.c |
| cosine | $BCBD04 | 2/2 | tools/ccheck.py, c/loader_map.c |
| show_stop_sideways | $BCC484 | 2/2 | tools/ccheck.py, c/loader_show.c |
| show_effect_59 | $BCC488 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_effect_2e | $BCC490 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_throw | $BCC84E | 31/31 | tools/ccheck.py, c/loader_show.c |
| find_type | $BCC8A4 | 8/8 | tools/ccheck.py, c/loader_show.c |
| show_end_object | $BCC8B3 | 4/4 | tools/ccheck.py, c/loader_show.c |
| show_effect_40 | $BCCB41 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_run_off | $BCCE4F | 8/8 | tools/ccheck.py, c/loader_show.c |
| show_turn_round | $BCCF91 | 4/4 | tools/ccheck.py, c/loader_show.c |
| show_jump | $BCCF9B | 5/5 | tools/ccheck.py, c/loader_show.c |
| show_effect_42_voice_6 | $BCD368 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_effect_59_voice_6 | $BCD370 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_first_changes | $BCD886 | 6/6 | tools/ccheck.py, c/loader_show.c |
| show_redraw_map | $BCDA55 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_next_but_one | $BCDA5C | 8/8 | tools/ccheck.py, c/loader_show.c |
| show_land_on_first | $BCE11C | 29/29 | tools/ccheck.py, c/loader_show.c |
| show_begin_to_fall | $BCE16E | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_land | $BCE175 | 10/10 | tools/ccheck.py, c/loader_show.c |
| show_float_down | $BCE727 | 5/5 | tools/ccheck.py, c/loader_show.c |
| show_object_8_moves | $BCE735 | 5/5 | tools/ccheck.py, c/loader_show.c |
| show_stop_at_top | $BCE743 | 6/6 | tools/ccheck.py, c/loader_show.c |
| show_rise | $BCE752 | 9/9 | tools/ccheck.py, c/loader_show.c |
| show_rise_slowly | $BCE76B | 10/10 | tools/ccheck.py, c/loader_show.c |
| show_object_7_to_first | $BCE787 | 7/7 | tools/ccheck.py, c/loader_show.c |
| show_first_bounces | $BCE7A1 | 10/10 | tools/ccheck.py, c/loader_show.c |
| show_first_lands | $BCE7BC | 9/9 | tools/ccheck.py, c/loader_show.c |
| show_effect_4a_voice_6 | $BCE7D4 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_effect_28 | $BCE7DC | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_end_object_too | $BCE920 | 4/4 | tools/ccheck.py, c/loader_show.c |
| show_hop | $BCE9DA | 7/7 | tools/ccheck.py, c/loader_show.c |
| show_effect_3f_voice_6 | $BCE9EE | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_land_and_break | $BCEC94 | 27/27 | tools/ccheck.py, c/loader_show.c |
| show_bounce | $BCECE3 | 11/11 | tools/ccheck.py, c/loader_show.c |
| show_come_to_rest | $BCED02 | 11/11 | tools/ccheck.py, c/loader_show.c |
| show_other_palette | $BCED21 | 8/8 | tools/ccheck.py, c/loader_show.c |
| show_effect_14 | $BCEDB3 | 3/3 | tools/ccheck.py, c/loader_show.c |
| show_two_pieces | $BCEE21 | 28/28 | tools/ccheck.py, c/loader_show.c |
| show_land_and_rise | $BCEE6B | 16/16 | tools/ccheck.py, c/loader_show.c |
| run_animation | $BCEFCA | 119/129 | tools/ccheck.py, c/loader_show.c |
| draw_ways | $BCF15C | 94/94 | tools/ccheck.py, c/loader_map.c |
| use_palette_far | $BDF210 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| use_palette | $BDF214 | 29/29 | tools/ccheck.py, c/objects_slots.c |
| change_palette | $BDF24F | 12/12 | tools/ccheck.py, c/objects_slots.c |
| reload_palette | $BDF269 | 8/8 | tools/ccheck.py, c/objects_slots.c |
| load_palette | $BDF27B | 57/57 | tools/ccheck.py, c/objects_slots.c |
| release_palette_far | $BDF2EB | 2/2 | tools/ccheck.py, c/objects_slots.c |
| release_palette | $BDF2EF | 9/9 | tools/ccheck.py, c/objects_slots.c |
| take_many_tiles | $BDF300 | 47/47 | tools/ccheck.py, c/objects_slots.c |
| take_tiles_far | $BDF357 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| take_tiles | $BDF35B | 22/22 | tools/ccheck.py, c/objects_slots.c |
| tiles_left | $BDF383 | 15/15 | tools/ccheck.py, c/objects_slots.c |
| free_tiles_far | $BDF39D | 2/2 | tools/ccheck.py, c/objects_slots.c |
| free_tiles | $BDF3A1 | 10/10 | tools/ccheck.py, c/objects_slots.c |
| new_object_far | $BDF3B3 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| new_object | $BDF3B7 | 15/15 | tools/ccheck.py, c/objects_slots.c |
| new_quiet_object_far | $BDF3D4 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| new_quiet_object | $BDF3D8 | 15/15 | tools/ccheck.py, c/objects_slots.c |
| new_object_with_many_tiles | $BDF3F5 | 10/10 | tools/ccheck.py, c/objects_slots.c |
| new_object_with_tiles | $BDF408 | 9/9 | tools/ccheck.py, c/objects_slots.c |
| new_quiet_object_with_tiles | $BDF419 | 9/9 | tools/ccheck.py, c/objects_slots.c |
| remove_if_left_or_above_or_below | $BDF42A | 3/3 | tools/ccheck.py, c/objects_slots.c |
| remove_if_beside_or_below | $BDF430 | 3/3 | tools/ccheck.py, c/objects_slots.c |
| remove_if_out | $BDF436 | 3/3 | tools/ccheck.py, c/objects_slots.c |
| collect_if_out | $BDF43C | 5/5 | tools/ccheck.py, c/objects_slots.c |
| remove_if_far_out | $BDF44A | 3/3 | tools/ccheck.py, c/objects_slots.c |
| clear_slot_if_out | $BDF450 | 4/4 | tools/ccheck.py, c/objects_slots.c |
| remove_sharing_if_out | $BDF45A | 3/3 | tools/ccheck.py, c/objects_slots.c |
| remove_sharing_object | $BDF460 | 19/19 | tools/ccheck.py, c/objects_slots.c |
| remove_object | $BDF48B | 5/5 | tools/ccheck.py, c/objects_slots.c |
| remove_object_keep_palette | $BDF498 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| clear_slot | $BDF49D | 4/4 | tools/ccheck.py, c/objects_slots.c |
| remove_object_keep_tiles | $BDF4A6 | 6/6 | tools/ccheck.py, c/objects_slots.c |
| new_small_object_far | $BDF4B4 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| new_small_object | $BDF4B8 | 13/13 | tools/ccheck.py, c/objects_slots.c |
| put_back_if_long_out | $BDF4CF | 15/15 | tools/ccheck.py, c/objects_list.c |
| put_back_if_out | $BDF4F4 | 7/7 | tools/ccheck.py, c/objects_list.c |
| put_back_if_far_out | $BDF503 | 8/8 | tools/ccheck.py, c/objects_list.c |
| put_back_if_far_current | $BDF515 | 1/1 | tools/ccheck.py, c/objects_list.c |
| put_back_if_far | $BDF517 | 194/194 | tools/ccheck.py, c/objects_list.c |
| put_back | $BDF6CB | 24/24 | tools/ccheck.py, c/objects_list.c |
| put_back_slot | $BDF6F6 | 24/24 | tools/ccheck.py, c/objects_list.c |
| beside_or_below | $BDF721 | 40/40 | tools/ccheck.py, c/objects_slots.c |
| left_or_above_or_below | $BDF773 | 29/29 | tools/ccheck.py, c/objects_slots.c |
| out_of_picture | $BDF7AE | 33/33 | tools/ccheck.py, c/objects_slots.c |
| out_of_picture_far | $BDF7F2 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| far_out_of_picture | $BDF7F6 | 33/33 | tools/ccheck.py, c/objects_slots.c |
| far_beside_picture | $BDF83E | 20/20 | tools/ccheck.py, c/objects_slots.c |
| far_beside_picture_far | $BDF867 | 2/2 | tools/ccheck.py, c/objects_slots.c |
| remove_sharing_if_flown_out | $BDF86B | 4/4 | tools/ccheck.py, c/objects_slots.c |
| remove_if_flown_out | $BDF874 | 4/4 | tools/ccheck.py, c/objects_slots.c |
| flown_out | $BDF87D | 23/23 | tools/ccheck.py, c/objects_slots.c |
| set_make_range_far | $BDF8A8 | 2/2 | tools/ccheck.py, c/objects_list.c |
| set_make_range | $BDF8AC | 11/11 | tools/ccheck.py, c/objects_list.c |
| make_objects | $BDF8C4 | 5/5 | tools/ccheck.py, c/objects_list.c |
| kind_14_quiet | $BDF8F7 | 0/18 | tools/ccheck.py, c/objects_list.c |
| kind_13_large | $BDF924 | 38/44 | tools/ccheck.py, c/objects_list.c |
| kind_7_early_without_tiles | $BDF994 | 0/11 | tools/ccheck.py, c/objects_list.c |
| kind_11_later | $BDF9AF | 8/9 | tools/ccheck.py, c/objects_list.c |
| kind_15_at_height | $BDF9C4 | 29/29 | tools/ccheck.py, c/objects_list.c |
| kind_3_at_the_edge | $BDFA0A | 21/21 | tools/ccheck.py, c/objects_list.c |
| kind_4_early | $BDFA36 | 10/10 | tools/ccheck.py, c/objects_list.c |
| kind_6_at_height | $BDFA53 | 24/24 | tools/ccheck.py, c/objects_list.c |
| kind_1_plain | $BDFA83 | 46/46 | tools/ccheck.py, c/objects_list.c |
| kind_16_at_height_without_tiles | $BDFAFD | 7/25 | tools/ccheck.py, c/objects_list.c |
| kind_2_without_tiles | $BDFB2F | 44/44 | tools/ccheck.py, c/objects_list.c |
| kind_5_group | $BDFB98 | 78/83 | tools/ccheck.py, c/objects_list.c |
| make_one_of_group | $BDFC7B | 62/69 | tools/ccheck.py, c/objects_list.c |
| kind_10_countdown | $BDFCEE | 7/24 | tools/ccheck.py, c/objects_list.c |
| kind_8_event | $BDFD22 | 23/23 | tools/ccheck.py, c/objects_list.c |
| event_1DF5_on | $BDFD53 | 3/3 | tools/ccheck.py, c/objects_list.c |
| event_1DF5_off | $BDFD5A | 2/2 | tools/ccheck.py, c/objects_list.c |
| event_bit_0_off | $BDFD68 | 4/4 | tools/ccheck.py, c/objects_list.c |
| event_dark | $BDFD72 | 7/7 | tools/ccheck.py, c/objects_list.c |
| event_light | $BDFD85 | 7/7 | tools/ccheck.py, c/objects_list.c |
| event_weather_0 | $BDFD98 | 2/2 | tools/ccheck.py, c/objects_list.c |
| event_weather_1 | $BDFD9D | 0/2 | tools/ccheck.py, c/objects_list.c |
| event_weather_2 | $BDFDA2 | 0/2 | tools/ccheck.py, c/objects_list.c |
| event_weather_3 | $BDFDA7 | 2/2 | tools/ccheck.py, c/objects_list.c |
| event_weather_4 | $BDFDAC | 3/3 | tools/ccheck.py, c/objects_list.c |
| event_weather_5 | $BDFDB3 | 7/7 | tools/ccheck.py, c/objects_list.c |
| event_bit_2_off | $BDFDCD | 4/4 | tools/ccheck.py, c/objects_list.c |
| start_object_list | $BDFDD7 | 60/60 | tools/ccheck.py, c/objects_list.c |
| kind_9_parts | $BDFE51 | 0/2 | tools/ccheck.py, c/objects_list.c |
| look_for_objects | $BDFE53 | 21/21 | tools/ccheck.py, c/objects_list.c |
| look_at_list | $BDFE8A | 14/14 | tools/ccheck.py, c/objects_list.c |
| follow_camera | $BDFE99 | 52/52 | tools/ccheck.py, c/objects_list.c |
| watch_passages | $BDFF00 | 77/80 | tools/ccheck.py, c/objects_list.c |
| passage_in_picture | $BDFFB5 | 32/32 | tools/ccheck.py, c/objects_list.c |
| turn_by_clock | $BE8000 | 25/25 | tools/ccheck.py, c/objects_anim.c |
| start_animation_of_new | $BE802F | 13/13 | tools/ccheck.py, c/objects_anim.c |
| start_animation_from_type_22 | $BE8044 | 8/8 | tools/ccheck.py, c/objects_anim.c |
| start_ridden_animation | $BE8054 | 25/25 | tools/ccheck.py, c/objects_anim.c |
| start_animation_of_animal | $BE8086 | 0/6 | tools/ccheck.py, c/objects_anim.c |
| start_rider_animation | $BE8092 | 9/9 | tools/ccheck.py, c/objects_anim.c |
| start_animation_of_kong | $BE80A4 | 5/5 | tools/ccheck.py, c/objects_anim.c |
| start_animation | $BE80AF | 18/18 | tools/ccheck.py, c/objects_anim.c |
| step_animation_keep_state | $BE80D2 | 7/7 | tools/ccheck.py, c/objects_anim.c |
| step_animation | $BE80E1 | 46/46 | tools/ccheck.py, c/objects_anim.c |
| start_simple_animation | $BE83F1 | 0/18 | tools/ccheck.py, c/objects_anim.c |
| step_simple_animation | $BE8414 | 0/71 | tools/ccheck.py, c/objects_anim.c |
| swim_now | $BE88FA | 0/5 | tools/ccheck.py, c/objects_kong_steps.c |
| song_12 | $BE8917 | 10/10 | tools/ccheck.py, c/objects_kong_steps.c |
| both_go_on | $BE8B0A | 4/14 | tools/ccheck.py, c/objects_kong_steps.c |
| end_of_cheer | $BE8B31 | 16/25 | tools/ccheck.py, c/objects_kong_steps.c |
| song_19 | $BE8B73 | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| when_told_62 | $BE8C82 | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| go_on_or_follow | $BE8CAA | 5/8 | tools/ccheck.py, c/objects_kong_steps.c |
| bubbles_ee12 | $BE8CF4 | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| flip_to_way | $BE8CFB | 12/12 | tools/ccheck.py, c/objects_kong_steps.c |
| swim_by_height | $BE8D40 | 20/20 | tools/ccheck.py, c/objects_kong_steps.c |
| swim_turn | $BE8D72 | 13/13 | tools/ccheck.py, c/objects_kong_steps.c |
| swim_level | $BE8DA9 | 19/19 | tools/ccheck.py, c/objects_kong_steps.c |
| kong_goes_to_5e | $BE8DEF | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| sets_take_or_throw | $BE8E8A | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| sets_carry | $BE8E91 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| barrel_taken | $BE8E98 | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| throw_barrel | $BE8EA7 | 27/27 | tools/ccheck.py, c/objects_kong_steps.c |
| put_barrel_down | $BE8EEC | 0/11 | tools/ccheck.py, c/objects_kong_steps.c |
| walk_with_1 | $BE8FA9 | 5/5 | tools/ccheck.py, c/objects_kong_steps.c |
| carry_with_48 | $BE90C1 | 5/5 | tools/ccheck.py, c/objects_kong_steps.c |
| carry_standing | $BE9134 | 14/14 | tools/ccheck.py, c/objects_kong_steps.c |
| carry_walking | $BE91B7 | 16/16 | tools/ccheck.py, c/objects_kong_steps.c |
| carry_slowly | $BE91DE | 11/11 | tools/ccheck.py, c/objects_kong_steps.c |
| end_roll | $BE9206 | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| rolls_no_more | $BE9245 | 6/6 | tools/ccheck.py, c/objects_kong_steps.c |
| stand_at_once | $BE9251 | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| end_roll_2 | $BE9255 | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| roll_again | $BE926B | 10/10 | tools/ccheck.py, c/objects_kong_steps.c |
| sets_roll | $BE92B1 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| next_of_roll | $BE92B8 | 28/28 | tools/ccheck.py, c/objects_kong_steps.c |
| on_listed_slope | $BE9301 | 38/77 | tools/ccheck.py, c/objects_kong_steps.c |
| roll_into_others | $BE94AB | 66/68 | tools/ccheck.py, c/objects_kong_steps.c |
| bubbles_de04 | $BE9598 | 4/9 | tools/ccheck.py, c/objects_kong_steps.c |
| wait_to_land | $BE9630 | 39/39 | tools/ccheck.py, c/objects_kong_steps.c |
| thrown_up | $BE96D6 | 12/12 | tools/ccheck.py, c/objects_kong_steps.c |
| fall_fast | $BE96F7 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| set_shaking_far | $BE96FE | 2/2 | tools/ccheck.py, c/objects_steps.c |
| set_shaking | $BE9702 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| bounce_on | $BE973A | 4/9 | tools/ccheck.py, c/objects_kong_steps.c |
| kong_goes_to_12 | $BE97CD | 0/2 | tools/ccheck.py, c/objects_kong_steps.c |
| to_13 | $BE980D | 0/4 | tools/ccheck.py, c/objects_kong_steps.c |
| turn_or_13 | $BE981C | 15/15 | tools/ccheck.py, c/objects_kong_steps.c |
| song_11 | $BE9839 | 11/11 | tools/ccheck.py, c/objects_kong_steps.c |
| lose_life_step | $BE9936 | 1/2 | tools/ccheck.py, c/objects_kong_steps.c |
| sets_dying | $BE993B | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0200 | $BE9942 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0500 | $BE9949 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| stop_dead | $BE9950 | 4/4 | tools/ccheck.py, c/objects_kong_steps.c |
| nobody_waits | $BE995A | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| kong_goes_to_0b | $BE998B | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| sway_at_edge | $BE9A71 | 10/10 | tools/ccheck.py, c/objects_kong_steps.c |
| go_on | $BE9C9A | 4/4 | tools/ccheck.py, c/objects_kong_steps.c |
| begin_to_walk | $BE9CA4 | 9/9 | tools/ccheck.py, c/objects_kong_steps.c |
| leave_bonus_room | $BE9CEE | 12/12 | tools/ccheck.py, c/objects_kong_steps.c |
| others_wait | $BE9D0C | 12/15 | tools/ccheck.py, c/objects_kong_steps.c |
| others_wait_too | $BE9DB2 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| run_off_hurt | $BE9DB9 | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| swim_off_hurt | $BE9DD2 | 0/8 | tools/ccheck.py, c/objects_kong_steps.c |
| run_on_no_more | $BE9E63 | 5/5 | tools/ccheck.py, c/objects_kong_steps.c |
| walk_to_run | $BE9E6F | 23/23 | tools/ccheck.py, c/objects_kong_steps.c |
| lead_stands | $BE9E99 | 26/26 | tools/ccheck.py, c/objects_kong_steps.c |
| walk_to_stand | $BE9EEE | 38/38 | tools/ccheck.py, c/objects_kong_steps.c |
| walks_again | $BE9F31 | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| to_run | $BE9FE5 | 22/23 | tools/ccheck.py, c/objects_kong_steps.c |
| run_to_stand | $BEA032 | 50/50 | tools/ccheck.py, c/objects_kong_steps.c |
| shake_0400 | $BEA0E8 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| first_slap | $BEA0EF | 6/6 | tools/ccheck.py, c/objects_kong_steps.c |
| next_slap | $BEA104 | 4/4 | tools/ccheck.py, c/objects_kong_steps.c |
| begin_to_sway | $BEA518 | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| stand_or_go | $BEA596 | 74/74 | tools/ccheck.py, c/objects_kong_steps.c |
| jump_away | $BEA692 | 0/10 | tools/ccheck.py, c/objects_kong_steps.c |
| walks_at_normal_speed | $BEA719 | 6/6 | tools/ccheck.py, c/objects_kong_steps.c |
| run_when_landed | $BEA728 | 12/12 | tools/ccheck.py, c/objects_kong_steps.c |
| sound_of_landing | $BEA73B | 11/11 | tools/ccheck.py, c/objects_kong_steps.c |
| faster_on_ground | $BEA759 | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| slide_when_steep | $BEA769 | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| go_on_from_landing | $BEA77C | 3/6 | tools/ccheck.py, c/objects_kong_steps.c |
| change_places_flying | $BEA78C | 5/5 | tools/ccheck.py, c/objects_kong_steps.c |
| kongs_change_places | $BEA799 | 11/16 | tools/ccheck.py, c/objects_kong_steps.c |
| jump_085a | $BEA7C5 | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| jump_0700 | $BEA7DA | 8/8 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0700_with_sound | $BEA7EF | 5/5 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0700_with_sound_2 | $BEA7FD | 0/5 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0800_with_sound | $BEA80B | 0/5 | tools/ccheck.py, c/objects_kong_steps.c |
| set_1E1D | $BEA8C4 | 0/3 | tools/ccheck.py, c/objects_steps.c |
| kong_goes_to_01 | $BEA8CB | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| turn_round_far | $BEA8D3 | 4/4 | tools/ccheck.py, c/objects_steps.c |
| turn_upside_down | $BEA8DD | 4/4 | tools/ccheck.py, c/objects_steps.c |
| make_85d1 | $BEA9E1 | 0/3 | tools/ccheck.py, c/objects_steps.c |
| duck_until_released | $BEABD2 | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| crawl_turn | $BEAC3D | 24/24 | tools/ccheck.py, c/objects_kong_steps.c |
| crawl_slowly | $BEAC7C | 21/21 | tools/ccheck.py, c/objects_kong_steps.c |
| lie | $BEACB7 | 17/20 | tools/ccheck.py, c/objects_kong_steps.c |
| kong_goes_to_57 | $BEACE9 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| make_85ed | $BEAEA1 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| float_to_middle | $BEAEA9 | 18/18 | tools/ccheck.py, c/objects_kong_steps.c |
| leap_forward | $BEAED6 | 0/7 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0200_too | $BEAEE8 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_0400 | $BEAEEF | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| make_two_868b | $BEAEF6 | 0/5 | tools/ccheck.py, c/objects_kong_steps.c |
| walks_at_normal_speed_2 | $BEB22B | 6/6 | tools/ccheck.py, c/objects_kong_steps.c |
| roll_phase_4 | $BEB23A | 4/4 | tools/ccheck.py, c/objects_kong_steps.c |
| roll_phase_0 | $BEB243 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| make_8611 | $BEB487 | 5/5 | tools/ccheck.py, c/objects_steps.c |
| kong_goes_to_0b_too | $BEB4F3 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| thrown_up_2 | $BEB6FF | 0/12 | tools/ccheck.py, c/objects_kong_steps.c |
| fall_fast_2 | $BEB720 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| sound_10_if_seen | $BEB918 | 3/5 | tools/ccheck.py, c/objects_steps.c |
| set_way_0400 | $BEB966 | 0/7 | tools/ccheck.py, c/objects_kong_steps.c |
| goes_to_0f6 | $BEB97F | 0/2 | tools/ccheck.py, c/objects_steps.c |
| swim_stop | $BEBA1B | 4/4 | tools/ccheck.py, c/objects_kong_steps.c |
| animal_goes_to_1b | $BEBB00 | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| animal_goes_to_1c | $BEBB07 | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| animal_goes_to_1d | $BEBB0E | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| ride_standing | $BEBB15 | 14/14 | tools/ccheck.py, c/objects_kong_steps.c |
| rider_goes_to_3f | $BEBB66 | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| goes_to_03e | $BEBBE2 | 0/2 | tools/ccheck.py, c/objects_steps.c |
| sets_swordfish | $BEBBFF | 0/3 | tools/ccheck.py, c/objects_kong_steps.c |
| protect_a_little | $BEBC06 | 0/7 | tools/ccheck.py, c/objects_kong_steps.c |
| begin_thrust | $BEBC17 | 0/13 | tools/ccheck.py, c/objects_kong_steps.c |
| rise_when_on_ground | $BEBC68 | 6/7 | tools/ccheck.py, c/objects_kong_steps.c |
| animal_goes_to_5b | $BEBC9E | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| ride_into_others | $BEBCA6 | 6/34 | tools/ccheck.py, c/objects_kong_steps.c |
| ride_running | $BEBD9A | 32/34 | tools/ccheck.py, c/objects_kong_steps.c |
| dust_of_rambi | $BEBDEA | 12/14 | tools/ccheck.py, c/objects_kong_steps.c |
| dust_of_expresso | $BEBE0F | 1/10 | tools/ccheck.py, c/objects_kong_steps.c |
| ride_slowly | $BEBE25 | 11/11 | tools/ccheck.py, c/objects_kong_steps.c |
| land_on_animal | $BEBE56 | 14/14 | tools/ccheck.py, c/objects_kong_steps.c |
| nobody_waits_too | $BEBEEE | 2/2 | tools/ccheck.py, c/objects_kong_steps.c |
| begin_mounting | $BEBEF2 | 0/5 | tools/ccheck.py, c/objects_kong_steps.c |
| shake_and_make_two | $BEC18A | 7/7 | tools/ccheck.py, c/objects_kong_steps.c |
| sets_ride | $BEC1A0 | 3/3 | tools/ccheck.py, c/objects_kong_steps.c |
| set_way_0400_2 | $BEC34D | 0/7 | tools/ccheck.py, c/objects_kong_steps.c |
| set_way_0400_3 | $BEC864 | 0/7 | tools/ccheck.py, c/objects_kong_steps.c |
| land_on_animal_when_touching | $BECAB0 | 0/5 | tools/ccheck.py, c/objects_kong_steps.c |
| next_18d | $BECC4A | 5/5 | tools/ccheck.py, c/objects_steps.c |
| next_18c | $BECC91 | 4/5 | tools/ccheck.py, c/objects_steps.c |
| look_where_it_goes | $BECD79 | 8/8 | tools/ccheck.py, c/objects_steps.c |
| goes_to_0e9 | $BECDA2 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| turn_with_0eb | $BECDA9 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| walk_on_with_0ed | $BECE33 | 0/4 | tools/ccheck.py, c/objects_steps.c |
| goes_to_0ed | $BECE50 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| turn_even_from_0_with_ef | $BECE58 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| state_0_with_0fb | $BECEAE | 5/5 | tools/ccheck.py, c/objects_steps.c |
| sound_06_if_seen | $BECFCC | 5/5 | tools/ccheck.py, c/objects_steps.c |
| goes_to_109 | $BECFEA | 2/2 | tools/ccheck.py, c/objects_steps.c |
| turn_with_10b | $BECFF1 | 10/10 | tools/ccheck.py, c/objects_steps.c |
| set_state_2_too | $BED050 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| make_8971 | $BED057 | 0/3 | tools/ccheck.py, c/objects_steps.c |
| let_out | $BED05F | 6/30 | tools/ccheck.py, c/objects_steps.c |
| goes_to_115 | $BED16C | 2/2 | tools/ccheck.py, c/objects_steps.c |
| next_by_state_4 | $BED1C3 | 0/7 | tools/ccheck.py, c/objects_steps.c |
| throw_up | $BED1D9 | 80/82 | tools/ccheck.py, c/objects_steps.c |
| turn_with_120 | $BED383 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| turned_to_11f | $BED3B7 | 5/5 | tools/ccheck.py, c/objects_steps.c |
| sound_of_kong | $BED45C | 11/11 | tools/ccheck.py, c/objects_steps.c |
| make_partner | $BED493 | 19/24 | tools/ccheck.py, c/objects_steps.c |
| wait_and_leap | $BED590 | 42/42 | tools/ccheck.py, c/objects_steps.c |
| begin_to_follow | $BED61B | 13/13 | tools/ccheck.py, c/objects_steps.c |
| follow_kong | $BED659 | 30/30 | tools/ccheck.py, c/objects_steps.c |
| follow_for_a_while | $BED6A0 | 22/22 | tools/ccheck.py, c/objects_steps.c |
| rest | $BED6F0 | 7/7 | tools/ccheck.py, c/objects_steps.c |
| stop_walking | $BED731 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| stop_at_once | $BED735 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| landed_11f | $BEDA53 | 6/6 | tools/ccheck.py, c/objects_steps.c |
| goes_to_148 | $BEDAD7 | 0/2 | tools/ccheck.py, c/objects_steps.c |
| goes_to_14e | $BEDAF4 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| turn_with_14f | $BEDB25 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| walk_on_with_14e | $BEDB6E | 5/5 | tools/ccheck.py, c/objects_steps.c |
| state_4_with_0fe | $BEDBDB | 4/4 | tools/ccheck.py, c/objects_steps.c |
| goes_to_15a | $BEDC4D | 2/2 | tools/ccheck.py, c/objects_steps.c |
| turn_with_15b | $BEDC72 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| set_state_0 | $BEDCA8 | 0/2 | tools/ccheck.py, c/objects_steps.c |
| sound_59_if_seen | $BEDCEB | 5/5 | tools/ccheck.py, c/objects_steps.c |
| turn_at_once | $BEDCF9 | 11/11 | tools/ccheck.py, c/objects_steps.c |
| look_at_kong_too | $BEDDFC | 10/10 | tools/ccheck.py, c/objects_steps.c |
| goes_to_166 | $BEDE15 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| state_0_and_B69BE7 | $BEDE1C | 2/2 | tools/ccheck.py, c/objects_steps.c |
| state_0_and_B69BE7_and_wait | $BEDE23 | 5/5 | tools/ccheck.py, c/objects_steps.c |
| make_8a09_once | $BEDE30 | 5/5 | tools/ccheck.py, c/objects_steps.c |
| take_missile | $BEDE3D | 18/20 | tools/ccheck.py, c/objects_steps.c |
| throw_missile | $BEDE6D | 29/30 | tools/ccheck.py, c/objects_steps.c |
| turn_with_16b | $BEDF4F | 0/9 | tools/ccheck.py, c/objects_steps.c |
| turned_to_16a | $BEDF86 | 0/5 | tools/ccheck.py, c/objects_steps.c |
| set_state_1 | $BEDFD9 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| leap_as_set | $BEDFE0 | 21/21 | tools/ccheck.py, c/objects_steps.c |
| next_flips | $BEE015 | 17/17 | tools/ccheck.py, c/objects_steps.c |
| turn_with_170 | $BEE069 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| turned_to_16f | $BEE091 | 5/5 | tools/ccheck.py, c/objects_steps.c |
| turn_with_173 | $BEE0E8 | 0/9 | tools/ccheck.py, c/objects_steps.c |
| turned_to_172 | $BEE11F | 0/5 | tools/ccheck.py, c/objects_steps.c |
| goes_to_178 | $BEE18D | 3/3 | tools/ccheck.py, c/objects_steps.c |
| goes_to_176 | $BEE1D6 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| turn_at_once_2 | $BEE1F9 | 11/11 | tools/ccheck.py, c/objects_steps.c |
| set_state_2 | $BEE2A8 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| shake_if_seen | $BEE344 | 3/5 | tools/ccheck.py, c/objects_steps.c |
| next_188_when_set | $BEE3C1 | 0/6 | tools/ccheck.py, c/objects_steps.c |
| harmless_again | $BEE3D1 | 0/8 | tools/ccheck.py, c/objects_steps.c |
| turn_with_187 | $BEE3EA | 7/9 | tools/ccheck.py, c/objects_steps.c |
| goes_to_185 | $BEE41C | 2/2 | tools/ccheck.py, c/objects_steps.c |
| one_less | $BEE47B | 6/6 | tools/ccheck.py, c/objects_steps.c |
| goes_to_15e | $BEE558 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| turn_with_15d | $BEE581 | 9/9 | tools/ccheck.py, c/objects_steps.c |
| turn_like_kong | $BEE5C7 | 7/9 | tools/ccheck.py, c/objects_steps.c |
| goes_to_192 | $BEE600 | 0/2 | tools/ccheck.py, c/objects_steps.c |
| make_two_f8e1 | $BEE63D | 6/6 | tools/ccheck.py, c/objects_steps.c |
| jump_far_or_at_kong | $BEE66E | 39/39 | tools/ccheck.py, c/objects_steps.c |
| make_f8c5_in_state_4 | $BEE768 | 0/7 | tools/ccheck.py, c/objects_steps.c |
| jump_again | $BEE77D | 4/8 | tools/ccheck.py, c/objects_steps.c |
| run_with_194 | $BEE7FE | 3/3 | tools/ccheck.py, c/objects_steps.c |
| faster_to_kong | $BEE808 | 30/30 | tools/ccheck.py, c/objects_steps.c |
| set_stage_4_with_199 | $BEE942 | 4/4 | tools/ccheck.py, c/objects_steps.c |
| flips_from_own6 | $BEE97A | 9/9 | tools/ccheck.py, c/objects_steps.c |
| mark_own1 | $BEEAA6 | 4/4 | tools/ccheck.py, c/objects_steps.c |
| stage_with_1a0 | $BEEABB | 14/14 | tools/ccheck.py, c/objects_steps.c |
| once_less | $BEEAE0 | 7/7 | tools/ccheck.py, c/objects_steps.c |
| fall_slowly_first | $BEEAF4 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| make_fde1 | $BEEB36 | 0/4 | tools/ccheck.py, c/objects_steps.c |
| make_fd07 | $BEEE51 | 0/4 | tools/ccheck.py, c/objects_steps.c |
| turn_and_clear_x | $BEEE5F | 2/2 | tools/ccheck.py, c/objects_steps.c |
| goes_to_1a6 | $BEEE66 | 0/2 | tools/ccheck.py, c/objects_steps.c |
| make_part | $BEEE6D | 16/16 | tools/ccheck.py, c/objects_steps.c |
| time_by_part | $BEEEA1 | 6/16 | tools/ccheck.py, c/objects_steps.c |
| remove_part | $BEEEBF | 0/15 | tools/ccheck.py, c/objects_steps.c |
| set_stage_2 | $BEEEE5 | 3/3 | tools/ccheck.py, c/objects_steps.c |
| make_fcbb | $BEEEEC | 5/5 | tools/ccheck.py, c/objects_steps.c |
| go_with_owner | $BEEEFD | 9/9 | tools/ccheck.py, c/objects_steps.c |
| shake_0200 | $BEEF15 | 2/2 | tools/ccheck.py, c/objects_steps.c |
| land_with_owner | $BEEF1C | 9/11 | tools/ccheck.py, c/objects_steps.c |
| run_objects | $BF8000 | 97/97 | tools/ccheck.py, c/objects_run.c |
| call_routine_of_type_2 | $BF808C | 4/4 | tools/ccheck.py, c/objects_run.c |
| make_room_for_tiles_far | $BF814D | 2/2 | tools/ccheck.py, c/objects_run.c |
| make_room_for_tiles | $BF8151 | 7/7 | tools/ccheck.py, c/objects_run.c |
| run_small_objects | $BF815E | 11/11 | tools/ccheck.py, c/objects_run.c |
| call_routine_of_type | $BF8176 | 4/4 | tools/ccheck.py, c/objects_run.c |
| hide_objects | $BF845F | 33/33 | tools/ccheck.py, c/player_state.c |
| run_kong_2 | $BF84A4 | 3/3 | tools/ccheck.py, c/player_state.c |
| run_kong_1 | $BF84AB | 13/13 | tools/ccheck.py, c/player_state.c |
| fall_freely | $BF8578 | 1/1 | tools/ccheck.py, c/player_state.c |
| move_freely | $BF857B | 5/5 | tools/ccheck.py, c/player_state.c |
| fall_and_move | $BF8589 | 1/1 | tools/ccheck.py, c/player_state.c |
| steer_and_move | $BF858C | 1/1 | tools/ccheck.py, c/player_state.c |
| move_and_animate | $BF8590 | 76/76 | tools/ccheck.py, c/player_state.c |
| sink_and_swim | $BF8663 | 1/1 | tools/ccheck.py, c/player_state.c |
| swim_and_animate | $BF8672 | 3/3 | tools/ccheck.py, c/player_state.c |
| set_swimming_animation_speed | $BF8689 | 42/42 | tools/ccheck.py, c/player_state.c |
| stop_at_borders | $BF86E9 | 20/20 | tools/ccheck.py, c/player_state.c |
| keep_picture_box | $BF8718 | 1/1 | tools/ccheck.py, c/player_state.c |
| keep_box | $BF871C | 23/23 | tools/ccheck.py, c/player_state.c |
| state_walk | $BF8756 | 13/13 | tools/ccheck.py, c/player_state.c |
| check_level_end | $BF8778 | 53/53 | tools/ccheck.py, c/player_state.c |
| state_jump | $BF87FD | 16/16 | tools/ccheck.py, c/player_state.c |
| take_rope | $BF8827 | 44/44 | tools/ccheck.py, c/player_state.c |
| mount | $BF8899 | 13/71 | tools/ccheck.py, c/player_state.c |
| check_flag_10 | $BF8953 | 23/23 | tools/ccheck.py, c/player_state.c |
| follow | $BF898F | 86/86 | tools/ccheck.py, c/player_way.c |
| distance_x | $BF8A70 | 7/7 | tools/ccheck.py, c/player_way.c |
| distance_y | $BF8A7E | 7/7 | tools/ccheck.py, c/player_way.c |
| take_animation_of_way | $BF8A8C | 20/20 | tools/ccheck.py, c/player_way.c |
| swap_come | $BF8ADB | 41/41 | tools/ccheck.py, c/player_way.c |
| hop_to_each_other | $BF8B00 | 35/35 | tools/ccheck.py, c/player_way.c |
| both_stand | $BF8B9F | 3/3 | tools/ccheck.py, c/player_way.c |
| stand | $BF8BA8 | 18/18 | tools/ccheck.py, c/player_way.c |
| put_at_goal | $BF8BC9 | 10/10 | tools/ccheck.py, c/player_way.c |
| swap_go | $BF8BDD | 9/9 | tools/ccheck.py, c/player_way.c |
| stop_at_goal | $BF8BF5 | 11/11 | tools/ccheck.py, c/player_way.c |
| follow_beside | $BF8C0E | 49/49 | tools/ccheck.py, c/player_way.c |
| walk_to_goal | $BF8C78 | 23/23 | tools/ccheck.py, c/player_way.c |
| want_to_turn | $BF8C9F | 16/16 | tools/ccheck.py, c/player_way.c |
| turn_round | $BF8CC1 | 25/25 | tools/ccheck.py, c/player_way.c |
| follow_back | $BF8D00 | 32/32 | tools/ccheck.py, c/player_way.c |
| state_tossed | $BF8D52 | 5/6 | tools/ccheck.py, c/player_state.c |
| state_8 | $BF8D61 | 5/6 | tools/ccheck.py, c/player_state.c |
| state_hurt_run | $BF8D70 | 35/35 | tools/ccheck.py, c/player_state.c |
| count_stopped | $BF8DCF | 12/12 | tools/ccheck.py, c/player_state.c |
| go_absent | $BF8DE8 | 7/7 | tools/ccheck.py, c/player_state.c |
| state_take_over | $BF8DFA | 95/169 | tools/ccheck.py, c/player_state.c |
| state_dying | $BF8FA7 | 17/17 | tools/ccheck.py, c/player_state.c |
| state_absent | $BF8FD3 | 1/1 | tools/ccheck.py, c/player_state.c |
| state_hurt | $BF8FD4 | 4/4 | tools/ccheck.py, c/player_state.c |
| state_take_over_wait | $BF8FE0 | 15/15 | tools/ccheck.py, c/player_state.c |
| state_thrown_back | $BF9009 | 3/3 | tools/ccheck.py, c/player_state.c |
| state_cart_jump | $BF9012 | 3/3 | tools/ccheck.py, c/player_state.c |
| state_plays | $BF901B | 1/1 | tools/ccheck.py, c/player_state.c |
| state_roll_start | $BF901F | 13/14 | tools/ccheck.py, c/player_state.c |
| stop_at_edge | $BF9044 | 7/7 | tools/ccheck.py, c/player_event.c |
| state_roll | $BF9054 | 11/11 | tools/ccheck.py, c/player_state.c |
| state_ride | $BF9073 | 23/32 | tools/ccheck.py, c/player_state.c |
| animal_hits | $BF90CB | 38/62 | tools/ccheck.py, c/player_state.c |
| state_ride_jump | $BF9169 | 10/10 | tools/ccheck.py, c/player_state.c |
| state_mounting | $BF9184 | 1/1 | tools/ccheck.py, c/player_state.c |
| state_carry | $BF9188 | 12/12 | tools/ccheck.py, c/player_state.c |
| state_take_or_throw | $BF91A8 | 7/7 | tools/ccheck.py, c/player_state.c |
| state_tyre_jump | $BF91BB | 7/7 | tools/ccheck.py, c/player_state.c |
| state_carry_jump | $BF91CE | 9/9 | tools/ccheck.py, c/player_state.c |
| state_exit | $BF91E5 | 14/14 | tools/ccheck.py, c/player_state.c |
| state_exit_fall | $BF922B | 15/15 | tools/ccheck.py, c/player_state.c |
| state_exit_walk | $BF9250 | 22/22 | tools/ccheck.py, c/player_state.c |
| state_exit_dark | $BF928B | 6/6 | tools/ccheck.py, c/player_state.c |
| leave_when_dark | $BF929C | 6/6 | tools/ccheck.py, c/player_state.c |
| state_door | $BF92AA | 21/21 | tools/ccheck.py, c/player_state.c |
| walk_animation | $BF92D9 | 9/12 | tools/ccheck.py, c/player_state.c |
| all_go_behind | $BF92F9 | 16/16 | tools/ccheck.py, c/player_state.c |
| put_behind | $BF931D | 5/5 | tools/ccheck.py, c/player_state.c |
| state_door_walk | $BF932A | 7/7 | tools/ccheck.py, c/player_state.c |
| state_float | $BF933D | 16/17 | tools/ccheck.py, c/player_state.c |
| state_duck | $BF9365 | 11/11 | tools/ccheck.py, c/player_state.c |
| swap_arc | $BF93FD | 115/115 | tools/ccheck.py, c/player_way.c |
| state_gone | $BF94A6 | 13/13 | tools/ccheck.py, c/player_state.c |
| state_rope | $BF94C7 | 46/46 | tools/ccheck.py, c/player_state.c |
| drop_from_rope | $BF953F | 5/5 | tools/ccheck.py, c/player_event.c |
| state_level_rope | $BF954C | 34/34 | tools/ccheck.py, c/player_state.c |
| state_crawl | $BF961A | 19/19 | tools/ccheck.py, c/player_state.c |
| state_shot | $BF964C | 73/73 | tools/ccheck.py, c/player_state.c |
| state_in_barrel | $BF9702 | 31/31 | tools/ccheck.py, c/player_state.c |
| state_shot_away | $BF9758 | 23/23 | tools/ccheck.py, c/player_state.c |
| state_swim | $BF9792 | 7/7 | tools/ccheck.py, c/player_state.c |
| state_glide | $BF97A5 | 13/13 | tools/ccheck.py, c/player_state.c |
| glide_gravity | $BF97C8 | 25/25 | tools/ccheck.py, c/player_state.c |
| state_2d | $BF9805 | 10/10 | tools/ccheck.py, c/player_state.c |
| state_in_cart | $BF9821 | 24/24 | tools/ccheck.py, c/player_state.c |
| state_held_51 | $BF9864 | 16/17 | tools/ccheck.py, c/player_state.c |
| state_swordfish | $BF9891 | 14/14 | tools/ccheck.py, c/player_state.c |
| sword_touches | $BF98B9 | 6/13 | tools/ccheck.py, c/player_state.c |
| thrust | $BF98DB | 8/18 | tools/ccheck.py, c/player_event.c |
| state_walk_in | $BF990A | 12/12 | tools/ccheck.py, c/player_state.c |
| end_walk_in | $BF9926 | 45/47 | tools/ccheck.py, c/player_state.c |
| walk_in_behind | $BF999A | 3/3 | tools/ccheck.py, c/player_way.c |
| follow_level_rope | $BF99A2 | 22/22 | tools/ccheck.py, c/player_way.c |
| follow_rope | $BF99DB | 50/61 | tools/ccheck.py, c/player_way.c |
| follow_barrel | $BF9A6B | 25/25 | tools/ccheck.py, c/player_way.c |
| follow_swim | $BF9AAC | 10/10 | tools/ccheck.py, c/player_way.c |
| swim_swap | $BF9AC9 | 35/35 | tools/ccheck.py, c/player_way.c |
| both_float | $BF9B22 | 3/3 | tools/ccheck.py, c/player_way.c |
| float_still | $BF9B2B | 17/17 | tools/ccheck.py, c/player_way.c |
| put_at_goal_swimming | $BF9B49 | 11/11 | tools/ccheck.py, c/player_way.c |
| swim_swap_other | $BF9B60 | 3/3 | tools/ccheck.py, c/player_way.c |
| state_swim_hurt_away | $BF9B68 | 21/21 | tools/ccheck.py, c/player_state.c |
| state_swim_hurt | $BF9B95 | 4/4 | tools/ccheck.py, c/player_state.c |
| state_fallen | $BF9BA1 | 14/15 | tools/ccheck.py, c/player_state.c |
| state_exit_slow | $BF9BC9 | 12/12 | tools/ccheck.py, c/player_state.c |
| swim_animation | $BF9BE9 | 5/8 | tools/ccheck.py, c/player_state.c |
| state_exit_slow_walk | $BF9BFE | 14/20 | tools/ccheck.py, c/player_state.c |
| state_exit_slow_dark | $BF9C33 | 5/5 | tools/ccheck.py, c/player_state.c |
| state_bonus_fallen | $BF9C3F | 9/9 | tools/ccheck.py, c/player_state.c |
| state_left_51 | $BF9C57 | 14/15 | tools/ccheck.py, c/player_state.c |
| state_walk_in_far | $BF9C7E | 23/23 | tools/ccheck.py, c/player_state.c |
| speak | $BF9CB5 | 16/16 | tools/ccheck.py, c/player_state.c |
| state_speaks | $BF9CD1 | 2/2 | tools/ccheck.py, c/player_state.c |
| state_speaks_behind | $BF9CD6 | 5/5 | tools/ccheck.py, c/player_state.c |
| state_won_dark | $BF9CE4 | 3/3 | tools/ccheck.py, c/player_state.c |
| state_won_nothing | $BF9CEC | 10/11 | tools/ccheck.py, c/player_state.c |
| state_come_out | $BF9D09 | 36/36 | tools/ccheck.py, c/player_state.c |
| end_come_out | $BF9D5F | 52/52 | tools/ccheck.py, c/player_state.c |
| state_in_start_barrel | $BF9DE0 | 3/3 | tools/ccheck.py, c/player_state.c |
| state_start_shot | $BF9DE7 | 19/19 | tools/ccheck.py, c/player_state.c |
| state_shot_away_dark | $BF9E15 | 9/9 | tools/ccheck.py, c/player_state.c |
| state_swim_thrown | $BF9E2F | 0/4 | tools/ccheck.py, c/player_state.c |
| state_swim_dying | $BF9E38 | 16/17 | tools/ccheck.py, c/player_state.c |
| state_thrust_ready | $BF9E5A | 10/10 | tools/ccheck.py, c/player_state.c |
| state_thrust | $BF9E76 | 0/11 | tools/ccheck.py, c/player_state.c |
| sword_hits | $BF9E95 | 6/26 | tools/ccheck.py, c/player_state.c |
| state_to_sign_room | $BF9EDB | 27/27 | tools/ccheck.py, c/player_state.c |
| keep_return_level | $BF9F27 | 17/17 | tools/ccheck.py, c/player_state.c |
| state_from_sign_room | $BF9F51 | 16/16 | tools/ccheck.py, c/player_state.c |
| state_leave_dark | $BF9F80 | 4/4 | tools/ccheck.py, c/player_state.c |
| state_still | $BF9F89 | 3/3 | tools/ccheck.py, c/player_state.c |
| state_slap | $BF9F90 | 9/9 | tools/ccheck.py, c/player_state.c |
| state_wait_start | $BF9FA7 | 19/28 | tools/ccheck.py, c/player_state.c |
| state_hurt_jump | $BF9FF3 | 16/16 | tools/ccheck.py, c/player_state.c |
| state_won | $BFA01E | 2/2 | tools/ccheck.py, c/player_state.c |
| state_swim_wait_start | $BFA023 | 19/28 | tools/ccheck.py, c/player_state.c |
| follow_state | $BFA067 | 9/9 | tools/ccheck.py, c/player_event.c |
| stay_at_holder | $BFA07C | 34/34 | tools/ccheck.py, c/player_event.c |
| limit_climbing | $BFA0D0 | 19/19 | tools/ccheck.py, c/player_event.c |
| check_rope_end | $BFA0F9 | 11/11 | tools/ccheck.py, c/player_event.c |
| roll_again_on_landing | $BFA110 | 15/15 | tools/ccheck.py, c/player_event.c |
| take_message | $BFA132 | 28/28 | tools/ccheck.py, c/player_event.c |
| lose_ground | $BFA176 | 25/27 | tools/ccheck.py, c/player_event.c |
| be_hit | $BFA1B9 | 74/74 | tools/ccheck.py, c/player_event.c |
| other_drops_carried | $BFA27F | 15/15 | tools/ccheck.py, c/player_event.c |
| drop_carried | $BFA29B | 27/27 | tools/ccheck.py, c/player_event.c |
| lose_animal | $BFA2DB | 29/48 | tools/ccheck.py, c/player_event.c |
| animal_runs_off | $BFA35C | 31/31 | tools/ccheck.py, c/player_event.c |
| take_message_swimming | $BFA3CA | 14/14 | tools/ccheck.py, c/player_event.c |
| be_hit_swimming | $BFA3E9 | 40/55 | tools/ccheck.py, c/player_event.c |
| to_front | $BFA47C | 4/4 | tools/ccheck.py, c/player_event.c |
| count_protection | $BFA485 | 33/33 | tools/ccheck.py, c/player_event.c |
| begin_protection | $BFA4D5 | 11/11 | tools/ccheck.py, c/player_event.c |
| crawl_or_push_out | $BFA4F2 | 17/17 | tools/ccheck.py, c/player_event.c |
| push_out_if_low | $BFA51E | 4/4 | tools/ccheck.py, c/player_event.c |
| push_out | $BFA527 | 22/22 | tools/ccheck.py, c/player_event.c |
| low_ceiling | $BFA55F | 27/27 | tools/ccheck.py, c/player_event.c |
| slide | $BFA599 | 15/15 | tools/ccheck.py, c/player_event.c |
| slope_pushes | $BFA5BE | 79/79 | tools/ccheck.py, c/player_event.c |
| fall_out | $BFA6E0 | 48/48 | tools/ccheck.py, c/player_event.c |
| jump_on_enemies | $BFA75B | 129/129 | tools/ccheck.py, c/player_event.c |
| throw_carried | $BFA8B3 | 21/21 | tools/ccheck.py, c/player_event.c |
| take_touches | $BFA8E3 | 15/15 | tools/ccheck.py, c/player_move.c |
| go_beside | $BFA8FE | 113/113 | tools/ccheck.py, c/player_way.c |
| change_animation | $BFA9FC | 5/5 | tools/ccheck.py, c/player_event.c |
| fly_to_goal | $BFAA08 | 13/13 | tools/ccheck.py, c/player_way.c |
| speed_for | $BFAA27 | 33/33 | tools/ccheck.py, c/player_way.c |
| set_animation_speed | $BFAACB | 233/233 | tools/ccheck.py, c/player_event.c |
| ground_drops_ahead | $BFAC49 | 31/31 | tools/ccheck.py, c/player_move.c |
| at_an_edge | $BFAC8E | 32/32 | tools/ccheck.py, c/player_move.c |
| depth_in_ground | $BFACFC | 17/17 | tools/ccheck.py, c/player_move.c |
| swim_with_ground | $BFAD23 | 104/111 | tools/ccheck.py, c/player_move.c |
| fall_kong | $BFAF81 | 7/7 | tools/ccheck.py, c/player_move.c |
| fall_70 | $BFAF97 | 13/13 | tools/ccheck.py, c/player_move.c |
| sink_kong | $BFAFB2 | 21/21 | tools/ccheck.py, c/player_move.c |
| step_x_far | $BFAFE0 | 2/2 | tools/ccheck.py, c/player_move.c |
| step_x | $BFAFE4 | 22/22 | tools/ccheck.py, c/player_move.c |
| step_y | $BFB012 | 22/22 | tools/ccheck.py, c/player_move.c |
| step_both | $BFB0BE | 40/40 | tools/ccheck.py, c/player_move.c |
| step_x_of | $BFB11A | 20/20 | tools/ccheck.py, c/player_move.c |
| step_y_of | $BFB147 | 20/20 | tools/ccheck.py, c/player_move.c |
| fall | $BFB174 | 10/10 | tools/ccheck.py, c/player_move.c |
| fall_slowly | $BFB18B | 10/10 | tools/ccheck.py, c/player_move.c |
| approach_x_kong | $BFB1A2 | 21/21 | tools/ccheck.py, c/player_move.c |
| approach_x_smooth | $BFB1D5 | 2/2 | tools/ccheck.py, c/player_move.c |
| approach_x | $BFB1DA | 29/29 | tools/ccheck.py, c/player_move.c |
| approach_y_far | $BFB216 | 2/2 | tools/ccheck.py, c/player_move.c |
| approach_y | $BFB22E | 26/26 | tools/ccheck.py, c/player_move.c |
| approach_x_plain_far | $BFB264 | 2/2 | tools/ccheck.py, c/player_move.c |
| approach_x_plain | $BFB268 | 26/26 | tools/ccheck.py, c/player_move.c |
| run_buttons | $BFB2C5 | 111/112 | tools/ccheck.py, c/player_buttons.c |
| press_up | $BFB3D3 | 9/9 | tools/ccheck.py, c/player_buttons.c |
| climb_up | $BFB40D | 14/14 | tools/ccheck.py, c/player_buttons.c |
| press_down | $BFB447 | 9/9 | tools/ccheck.py, c/player_buttons.c |
| climb_down | $BFB480 | 13/13 | tools/ccheck.py, c/player_buttons.c |
| duck | $BFB49F | 50/50 | tools/ccheck.py, c/player_buttons.c |
| speed_with_y | $BFB52C | 37/37 | tools/ccheck.py, c/player_buttons.c |
| running_speed | $BFB581 | 27/27 | tools/ccheck.py, c/player_buttons.c |
| walking_speed | $BFB5BC | 24/27 | tools/ccheck.py, c/player_buttons.c |
| press_left | $BFB5F7 | 4/4 | tools/ccheck.py, c/player_buttons.c |
| push_left | $BFB623 | 5/5 | tools/ccheck.py, c/player_buttons.c |
| roll_left | $BFB62D | 35/35 | tools/ccheck.py, c/player_buttons.c |
| face_left | $BFB67D | 5/5 | tools/ccheck.py, c/player_buttons.c |
| turn_and_walk_left | $BFB689 | 4/4 | tools/ccheck.py, c/player_buttons.c |
| walk_left | $BFB694 | 48/48 | tools/ccheck.py, c/player_buttons.c |
| press_right | $BFB70E | 4/4 | tools/ccheck.py, c/player_buttons.c |
| push_right | $BFB73A | 5/5 | tools/ccheck.py, c/player_buttons.c |
| roll_right | $BFB744 | 31/31 | tools/ccheck.py, c/player_buttons.c |
| face_right | $BFB78C | 5/5 | tools/ccheck.py, c/player_buttons.c |
| turn_and_walk_right | $BFB798 | 4/4 | tools/ccheck.py, c/player_buttons.c |
| walk_right | $BFB7A3 | 46/46 | tools/ccheck.py, c/player_buttons.c |
| step_in_front | $BFB84A | 22/22 | tools/ccheck.py, c/player_buttons.c |
| press_a | $BFB879 | 4/4 | tools/ccheck.py, c/player_buttons.c |
| get_off | $BFB881 | 50/61 | tools/ccheck.py, c/player_buttons.c |
| press_b | $BFB926 | 4/4 | tools/ccheck.py, c/player_buttons.c |
| note_b | $BFB92E | 9/9 | tools/ccheck.py, c/player_buttons.c |
| jump | $BFB940 | 144/144 | tools/ccheck.py, c/player_buttons.c |
| jump_off_rope | $BFBAB8 | 52/53 | tools/ccheck.py, c/player_buttons.c |
| tell_holder | $BFBB41 | 6/6 | tools/ccheck.py, c/player_buttons.c |
| hold_kong | $BFBB4E | 6/6 | tools/ccheck.py, c/player_buttons.c |
| be_held | $BFBB58 | 62/62 | tools/ccheck.py, c/player_buttons.c |
| swim_stroke | $BFBBF8 | 17/18 | tools/ccheck.py, c/player_buttons.c |
| stroke_speed | $BFBC25 | 11/11 | tools/ccheck.py, c/player_buttons.c |
| press_x | $BFBC3D | 7/7 | tools/ccheck.py, c/player_buttons.c |
| let_go | $BFBC4F | 28/28 | tools/ccheck.py, c/player_buttons.c |
| press_y_by_state | $BFBC94 | 4/4 | tools/ccheck.py, c/player_buttons.c |
| press_thrust | $BFBC9C | 10/12 | tools/ccheck.py, c/player_buttons.c |
| press_y | $BFBCB4 | 34/34 | tools/ccheck.py, c/player_buttons.c |
| slap_ground | $BFBCE3 | 26/26 | tools/ccheck.py, c/player_buttons.c |
| begin_roll | $BFBD98 | 37/37 | tools/ccheck.py, c/player_buttons.c |
| roll_on | $BFBDF2 | 18/18 | tools/ccheck.py, c/player_buttons.c |
| pick_up | $BFBE82 | 49/49 | tools/ccheck.py, c/player_buttons.c |
| clear_flag_10 | $BFBF0E | 5/5 | tools/ccheck.py, c/player_buttons.c |
| note_y | $BFBF1A | 11/11 | tools/ccheck.py, c/player_buttons.c |
| press_start | $BFBF35 | 24/24 | tools/ccheck.py, c/player_buttons.c |
| choose_level_number | $BFBF77 | 19/19 | tools/ccheck.py, c/player_buttons.c |
| take_over | $BFBFA4 | 18/18 | tools/ccheck.py, c/player_buttons.c |
| press_select | $BFBFCF | 4/4 | tools/ccheck.py, c/player_buttons.c |
| change_places | $BFBFD7 | 72/96 | tools/ccheck.py, c/player_buttons.c |
| both_clap | $BFC08B | 8/8 | tools/ccheck.py, c/player_buttons.c |
| stop_and_clap | $BFC0A0 | 20/20 | tools/ccheck.py, c/player_buttons.c |
| clap | $BFC0C6 | 21/21 | tools/ccheck.py, c/player_buttons.c |
| remember_places | $BFC121 | 15/15 | tools/ccheck.py, c/player_buttons.c |
| swim_past_each_other | $BFC190 | 23/23 | tools/ccheck.py, c/player_buttons.c |
| play_other_kong | $BFC1BF | 12/12 | tools/ccheck.py, c/player_buttons.c |
| press_no_left_or_right | $BFC1DB | 4/4 | tools/ccheck.py, c/player_buttons.c |
| stand_still | $BFC1E3 | 6/6 | tools/ccheck.py, c/player_buttons.c |
| press_no_up_or_down | $BFC1F2 | 8/8 | tools/ccheck.py, c/player_buttons.c |
| press_b_not | $BFC20A | 5/5 | tools/ccheck.py, c/player_buttons.c |
| write_way | $BFC392 | 24/24 | tools/ccheck.py, c/player_way.c |
| write_place | $BFC3C8 | 74/74 | tools/ccheck.py, c/player_way.c |
| follow_way | $BFC486 | 86/86 | tools/ccheck.py, c/player_way.c |
| follow_way_swimming | $BFC55A | 31/31 | tools/ccheck.py, c/player_way.c |
| run_shown_only | $BFC697 | 12/19 | tools/ccheck.py, c/things_effect.c |
| run_plain_mover | $BFC707 | 8/10 | tools/ccheck.py, c/things_effect.c |
| take_defeat_far | $BFC722 | 2/2 | tools/ccheck.py, c/things_touch.c |
| take_defeat | $BFC726 | 16/16 | tools/ccheck.py, c/things_touch.c |
| hurt_on_touch_far | $BFC747 | 2/2 | tools/ccheck.py, c/things_touch.c |
| hurt_on_touch | $BFC74B | 7/7 | tools/ccheck.py, c/things_touch.c |
| hurt_unless_beaten_far | $BFC75C | 2/2 | tools/ccheck.py, c/things_touch.c |
| hurt_unless_beaten_in_box | $BFC760 | 3/3 | tools/ccheck.py, c/things_touch.c |
| hurt_unless_beaten | $BFC768 | 1/1 | tools/ccheck.py, c/things_touch.c |
| hurt_weaker_kong | $BFC76C | 22/22 | tools/ccheck.py, c/things_touch.c |
| strike_kong | $BFC79E | 7/7 | tools/ccheck.py, c/things_touch.c |
| strike_kong_far | $BFC7AF | 0/2 | tools/ccheck.py, c/things_touch.c |
| hurt_unless_from_barrel_far | $BFC7BF | 2/2 | tools/ccheck.py, c/things_touch.c |
| hurt_unless_from_barrel | $BFC7C3 | 18/19 | tools/ccheck.py, c/things_touch.c |
| run_type_29 | $BFC7EB | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_type_06 | $BFC869 | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_animated_in_picture | $BFC938 | 2/2 | tools/ccheck.py, c/things_effect.c |
| run_animated | $BFC940 | 1/1 | tools/ccheck.py, c/things_effect.c |
| stay_with_rider | $BFC944 | 24/24 | tools/ccheck.py, c/things_barrel.c |
| run_glow | $BFCA1B | 15/15 | tools/ccheck.py, c/things_barrel.c |
| free_second_kong | $BFCA43 | 51/51 | tools/ccheck.py, c/things_barrel.c |
| begin_arc | $BFCABF | 35/35 | tools/ccheck.py, c/things_barrel.c |
| run_animal | $BFCB38 | 6/6 | tools/ccheck.py, c/things_animal.c |
| stay_with_owner | $BFCD54 | 24/24 | tools/ccheck.py, c/things_barrel.c |
| take_message_free | $BFCD8F | 36/36 | tools/ccheck.py, c/things_barrel.c |
| take_message_held | $BFCDEB | 63/108 | tools/ccheck.py, c/things_barrel.c |
| run_barrel | $BFCF0C | 6/6 | tools/ccheck.py, c/things_barrel.c |
| fall_and_roll | $BFCF96 | 7/7 | tools/ccheck.py, c/things_barrel.c |
| turn_at_new_wall | $BFD23C | 17/17 | tools/ccheck.py, c/things_barrel.c |
| roll_and_bounce | $BFD263 | 20/20 | tools/ccheck.py, c/things_barrel.c |
| make_splinters_far | $BFD2F8 | 2/2 | tools/ccheck.py, c/things_barrel.c |
| make_splinters | $BFD2FC | 6/6 | tools/ccheck.py, c/things_barrel.c |
| two_splinters | $BFD311 | 5/5 | tools/ccheck.py, c/things_barrel.c |
| hit_enemies_far | $BFD320 | 2/2 | tools/ccheck.py, c/things_barrel.c |
| hit_enemies_13 | $BFD324 | 2/2 | tools/ccheck.py, c/things_barrel.c |
| hit_enemies_3 | $BFD329 | 1/1 | tools/ccheck.py, c/things_barrel.c |
| hit_enemies | $BFD32C | 31/33 | tools/ccheck.py, c/things_barrel.c |
| hit_kong | $BFD386 | 18/20 | tools/ccheck.py, c/things_barrel.c |
| new_wall | $BFD3B8 | 13/15 | tools/ccheck.py, c/things_barrel.c |
| has_landed | $BFD3D0 | 9/9 | tools/ccheck.py, c/things_barrel.c |
| run_type_18 | $BFD3E1 | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_animated_17 | $BFD4DB | 1/1 | tools/ccheck.py, c/things_effect.c |
| run_flying_banana | $BFD4DF | 19/19 | tools/ccheck.py, c/things_pickup.c |
| run_letter_in_corner | $BFD50C | 5/5 | tools/ccheck.py, c/things_pickup.c |
| run_letter | $BFD6CF | 76/76 | tools/ccheck.py, c/things_pickup.c |
| run_bunch | $BFD7A3 | 5/5 | tools/ccheck.py, c/things_pickup.c |
| fly_to_counter | $BFD8DB | 53/57 | tools/ccheck.py, c/things_pickup.c |
| drop_and_land | $BFD946 | 0/5 | tools/ccheck.py, c/things_pickup.c |
| add_bananas_far | $BFD953 | 2/2 | tools/ccheck.py, c/things_sound.c |
| add_bananas | $BFD957 | 7/7 | tools/ccheck.py, c/things_sound.c |
| run_exit | $BFD967 | 17/17 | tools/ccheck.py, c/things_exit.c |
| run_exit_51 | $BFD993 | 19/36 | tools/ccheck.py, c/things_exit.c |
| run_doorway | $BFD9E9 | 25/36 | tools/ccheck.py, c/things_exit.c |
| run_type_20 | $BFDA4B | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_bouncer | $BFDA99 | 6/6 | tools/ccheck.py, c/things_enemy.c |
| direction_from_other_far | $BFDB5A | 0/2 | tools/ccheck.py, c/things_effect.c |
| direction_from_other | $BFDBC3 | 0/91 | tools/ccheck.py, c/things_effect.c |
| stands_on_far | $BFDC76 | 2/2 | tools/ccheck.py, c/things_touch.c |
| stands_on | $BFDC7A | 5/5 | tools/ccheck.py, c/things_touch.c |
| run_fixed_tyre | $BFDD2C | 6/6 | tools/ccheck.py, c/things_tyre.c |
| run_moving_tyre | $BFDE2B | 6/6 | tools/ccheck.py, c/things_tyre.c |
| run_tyre | $BFDEBB | 6/6 | tools/ccheck.py, c/things_tyre.c |
| run_type_1A | $BFE0C4 | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_flyer | $BFE136 | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_hidden | $BFE189 | 5/5 | tools/ccheck.py, c/things_barrel.c |
| feel_knocks | $BFE1C7 | 20/20 | tools/ccheck.py, c/things_barrel.c |
| open_hidden | $BFE212 | 11/11 | tools/ccheck.py, c/things_barrel.c |
| let_out_hidden | $BFE233 | 19/19 | tools/ccheck.py, c/things_barrel.c |
| run_waiting | $BFE291 | 2/2 | tools/ccheck.py, c/things_barrel.c |
| run_blast | $BFE296 | 63/63 | tools/ccheck.py, c/things_barrel.c |
| blast_enemies | $BFE34E | 18/18 | tools/ccheck.py, c/things_barrel.c |
| throw_out_of_picture | $BFE37A | 17/17 | tools/ccheck.py, c/things_barrel.c |
| run_animated_of_list | $BFE3A2 | 3/3 | tools/ccheck.py, c/things_effect.c |
| run_cannon | $BFE3AB | 6/6 | tools/ccheck.py, c/things_cannon.c |
| run_animated_3a | $BFEA7B | 2/2 | tools/ccheck.py, c/things_effect.c |
| run_passing_platform | $BFEA80 | 7/7 | tools/ccheck.py, c/things_platform.c |
| run_platform | $BFEA94 | 6/6 | tools/ccheck.py, c/things_platform.c |
| move_with_riders_far | $BFEB1F | 2/2 | tools/ccheck.py, c/things_platform.c |
| move_with_riders | $BFEB23 | 21/21 | tools/ccheck.py, c/things_platform.c |
| run_flying_37 | $BFECCA | 2/2 | tools/ccheck.py, c/things_effect.c |
| run_level_rope | $BFECD1 | 7/7 | tools/ccheck.py, c/things_rope.c |
| run_rope | $BFEE60 | 6/6 | tools/ccheck.py, c/things_rope.c |
| run_flying_3c | $BFEFCC | 2/2 | tools/ccheck.py, c/things_effect.c |
| run_flying_3b | $BFEFD3 | 2/2 | tools/ccheck.py, c/things_effect.c |
| run_flying_0f | $BFEFDA | 2/2 | tools/ccheck.py, c/things_effect.c |
| run_jumping_out | $BFEFE1 | 6/6 | tools/ccheck.py, c/things_effect.c |
| run_type_2F | $BFF035 | 6/6 | tools/ccheck.py, c/things_enemy.c |
| run_walker | $BFF15A | 6/6 | tools/ccheck.py, c/things_enemy.c |
| move_by_number_far | $BFF1E9 | 2/2 | tools/ccheck.py, c/things_move.c |
| move_by_number | $BFF1ED | 4/4 | tools/ccheck.py, c/things_move.c |
| sway_up_down | $BFF5E7 | 36/36 | tools/ccheck.py, c/things_move.c |
| sway_sideways | $BFF63F | 36/36 | tools/ccheck.py, c/things_move.c |
| times_radius | $BFF7CC | 19/19 | tools/ccheck.py, c/things_move.c |
| give_way | $BFF87E | 0/24 | tools/ccheck.py, c/things_move.c |
| gone_far_enough | $BFF90D | 0/17 | tools/ccheck.py, c/things_move.c |
| random_8_far | $BFFA92 | 2/2 | tools/ccheck.py, c/things_sound.c |
| random_8 | $BFFA96 | 19/19 | tools/ccheck.py, c/things_sound.c |
| random_16_far | $BFFAB6 | 2/2 | tools/ccheck.py, c/things_sound.c |
| random_16 | $BFFABA | 13/13 | tools/ccheck.py, c/things_sound.c |
| count_defeated_far | $BFFAD1 | 2/2 | tools/ccheck.py, c/things_sound.c |
| count_defeated | $BFFAD5 | 10/10 | tools/ccheck.py, c/things_sound.c |
| sound_of_defeat | $BFFAEE | 29/37 | tools/ccheck.py, c/things_sound.c |
| two_effects | $BFFB50 | 4/4 | tools/ccheck.py, c/things_sound.c |
| effect_voice_4_far | $BFFB5E | 2/2 | tools/ccheck.py, c/things_sound.c |
| effect_voice_4 | $BFFB62 | 4/4 | tools/ccheck.py, c/things_sound.c |
| effect_voice_5_far | $BFFB71 | 2/2 | tools/ccheck.py, c/things_sound.c |
| effect_voice_5 | $BFFB75 | 6/6 | tools/ccheck.py, c/things_sound.c |
| effect_voice_6_far | $BFFB8F | 2/2 | tools/ccheck.py, c/things_sound.c |
| effect_voice_6 | $BFFB93 | 7/7 | tools/ccheck.py, c/things_sound.c |
| effect_voice_7_far | $BFFBA2 | 2/2 | tools/ccheck.py, c/things_sound.c |
| effect_voice_7 | $BFFBA6 | 12/12 | tools/ccheck.py, c/things_sound.c |
| move_and_look_ahead | $BFFBAE | 21/21 | tools/ccheck.py, c/things_move.c |
| touch_and_move | $BFFBE0 | 3/3 | tools/ccheck.py, c/things_move.c |
| move_with_ground | $BFFBE7 | 148/148 | tools/ccheck.py, c/things_move.c |
| run_for_a_time | $BFFD54 | 6/6 | tools/ccheck.py, c/things_effect.c |
| run_model | $BFFD64 | 5/5 | tools/ccheck.py, c/things_effect.c |
| effect_asked_for | $BFFD71 | 0/12 | tools/ccheck.py, c/things_sound.c |
| cheer_level_won | $BFFD8C | 2/2 | tools/ccheck.py, c/things_sound.c |
| cheer_boss_won | $BFFDA6 | 11/11 | tools/ccheck.py, c/things_sound.c |

## Not compared
Runs of instructions inside NATIVE routines that no compared call has run. Why: `?` in src/ means that nothing has ever run them, in the program or in the emulator;
the others ran in a play but not in a compared call (the recordings and levels of the cover files do not get there, or the call was one that cannot be compared).

| range | instructions | why |
|---|---|---|
| $8080E3-$8080E3 level_frame | 1 | never seen running |
| $8080F5-$8080F5 cranky_frame | 1 | ran in a play, not in a compared call |
| $8082B3-$8082B6 load_chosen_level | 2 | never seen running |
| $8082D2-$8082EA load_level_again | 12 | never seen running |
| $808344-$808364 load_level_parts_again | 10 | never seen running |
| $8083E8-$8083F3 finish_loading | 5 | ran in a play, not in a compared call |
| $8088DE-$8088E5 way_out | 4 | never seen running |
| $8088EA-$8088ED way_out | 2 | never seen running |
| $8098CA-$8098CA frame_dark_mine | 1 | ran in a play, not in a compared call |
| $809B5F-$809B81 run_pause | 13 | ran in a play, not in a compared call |
| $809E27-$809E27 start_camera | 1 | ran in a play, not in a compared call |
| $809E33-$809E33 start_camera | 1 | ran in a play, not in a compared call |
| $809F6A-$809F6E read_column_any | 2 | ran in a play, not in a compared call |
| $80A344-$80A34D draw_bananas | 4 | never seen running |
| $80A3B3-$80A3B3 draw_bananas | 1 | never seen running |
| $80B7F4-$80B7F4 flicker_lights | 1 | never seen running |
| $80B808-$80B808 flicker_lights | 1 | never seen running |
| $80BE79-$80BE79 logo_frame | 1 | never seen running |
| $80BEA7-$80BEA7 logo_frame | 1 | never seen running |
| $80C0D4-$80C0D5 logo_frame | 2 | ran in a play, not in a compared call |
| $80C147-$80C14A check_pads_plugged_in | 2 | never seen running |
| $80C223-$80C224 language_screen | 2 | ran in a play, not in a compared call |
| $80CDAF-$80CDAF intro_frame | 1 | never seen running |
| $80CDC2-$80CDC2 intro_frame | 1 | never seen running |
| $80CDE1-$80CDE1 intro_frame | 1 | never seen running |
| $80CEDD-$80CEDE intro_frame | 2 | ran in a play, not in a compared call |
| $80DB35-$80DB36 waving_title_frame | 2 | ran in a play, not in a compared call |
| $80DF2E-$80DF2F game_over_frame | 2 | ran in a play, not in a compared call |
| $80E128-$80E129 player_choice_frame | 2 | ran in a play, not in a compared call |
| $80E386-$80E395 map_of_place | 6 | never seen running |
| $80E3A0-$80E3AC map_of_place | 5 | never seen running |
| $80E66D-$80E66D find_free_actor | 1 | never seen running |
| $80E8BE-$80E8BF map_frame | 2 | ran in a play, not in a compared call |
| $80EA54-$80EA55 warning_frame | 2 | never seen running |
| $80EB5B-$80EB5C cranky_screen | 2 | never seen running |
| $80EB7C-$80EBED cranky_screen | 37 | never seen running |
| $80EC00-$80EC14 cranky_screen | 7 | never seen running |
| $80EC5A-$80EC81 cranky_screen | 17 | ran in a play, not in a compared call |
| $80ECAC-$80ECAC cranky_screen | 1 | ran in a play, not in a compared call |
| $80EDE1-$80EDEA place_kongs | 4 | never seen running |
| $80EF8A-$80EF8B cranky_frame | 2 | ran in a play, not in a compared call |
| $80F083-$80F09E candy_screen | 12 | ran in a play, not in a compared call |
| $80F225-$80F226 candy_frame | 2 | ran in a play, not in a compared call |
| $80F2FF-$80F300 copyright_frame | 2 | ran in a play, not in a compared call |
| $80F3D1-$80F3D2 title_frame | 2 | ran in a play, not in a compared call |
| $80F4F6-$80F53D funky_screen | 29 | never seen running |
| $80F6B6-$80F6B7 funky_frame | 2 | ran in a play, not in a compared call |
| $80F96D-$80F96D game_choice_frame | 1 | never seen running |
| $80FACC-$80FACC game_choice_frame | 1 | never seen running |
| $80FB8C-$80FB8D game_choice_frame | 2 | ran in a play, not in a compared call |
| $80FC44-$80FC49 language_frame | 3 | never seen running |
| $80FC5C-$80FC5C language_frame | 1 | never seen running |
| $80FC8A-$80FC8B language_frame | 2 | ran in a play, not in a compared call |
| $81D5F0-$81D600 wait_for_end_of_credits | 7 | ran in a play, not in a compared call |
| $81D937-$81D93E step_cast_script | 4 | never seen running |
| $B5841F-$B58423 set_light_switch_near | 2 | ran in a play, not in a compared call |
| $B58424-$B5845E take_palette_by_level_1 | 24 | ran in a play, not in a compared call |
| $B58474-$B58492 take_palette_by_level_2 | 13 | ran in a play, not in a compared call |
| $B584AF-$B584B2 take_palette_by_level_3 | 2 | ran in a play, not in a compared call |
| $B58532-$B58549 look_as_the_level_1 | 8 | 4 never seen running, the others not in a compared call |
| $B6A6AF-$B6A6CC breaks_cart | 11 | ran in a play, not in a compared call |
| $B6AB89-$B6AB8F fly_path | 3 | ran in a play, not in a compared call |
| $B6B02E-$B6B039 burn_fuel | 5 | never seen running |
| $B6B07F-$B6B084 type_5c | 3 | ran in a play, not in a compared call |
| $B6C39D-$B6C3C4 drum_is_hit | 16 | never seen running |
| $B6C40F-$B6C41A type_6b | 4 | never seen running |
| $B6C4BF-$B6C4BF type_6a | 1 | ran in a play, not in a compared call |
| $B6C87B-$B6C8DB place_in_row | 42 | ran in a play, not in a compared call |
| $B6CB00-$B6CB0B compare_with_last | 6 | ran in a play, not in a compared call |
| $B6CB47-$B6CB53 compare_with_place | 6 | 3 never seen running, the others not in a compared call |
| $B6CB5C-$B6CB5C compare_with_place | 1 | ran in a play, not in a compared call |
| $B6CD18-$B6CD35 game_won | 14 | never seen running |
| $B6CD40-$B6CD43 game_won | 2 | ran in a play, not in a compared call |
| $B6CD63-$B6CD72 game_won | 8 | ran in a play, not in a compared call |
| $B6CD8A-$B6CD8C remove_member | 2 | ran in a play, not in a compared call |
| $B6CD99-$B6CDAE make_real_prize | 11 | ran in a play, not in a compared call |
| $B6CDB5-$B6CDDB game_lost | 14 | ran in a play, not in a compared call |
| $B6CDDC-$B6CDFA smoke_member | 14 | ran in a play, not in a compared call |
| $B6CE31-$B6CE42 smoke_alone | 8 | never seen running |
| $B6D00E-$B6D052 give_prize | 27 | never seen running |
| $B6D2A4-$B6D2B6 make_member_4 | 9 | ran in a play, not in a compared call |
| $B6D2B7-$B6D2C9 make_member_5 | 9 | ran in a play, not in a compared call |
| $B6D394-$B6D3AE sound_of_prize | 11 | ran in a play, not in a compared call |
| $B6D4AB-$B6D4AB show_prize | 1 | ran in a play, not in a compared call |
| $B6D4CC-$B6D4CC show_prize | 1 | ran in a play, not in a compared call |
| $B6D7AE-$B6D7B6 card_is_touched | 4 | ran in a play, not in a compared call |
| $B6D89D-$B6D8A9 change_radius | 6 | 1 never seen running, the others not in a compared call |
| $B6D8BF-$B6D8DA flicker_card | 11 | ran in a play, not in a compared call |
| $B6D8E0-$B6D901 flicker_card | 13 | ran in a play, not in a compared call |
| $B6D91F-$B6D953 sparkle | 21 | ran in a play, not in a compared call |
| $B6DF63-$B6DF63 bee_touch | 1 | never seen running |
| $B6DFC9-$B6DFDF bee_touch | 8 | ran in a play, not in a compared call |
| $B6E4FD-$B6E510 bird_touch | 8 | never seen running |
| $B6E58E-$B6E5BF bird_touch | 19 | ran in a play, not in a compared call |
| $B6F428-$B6F42B shoot_kong_far | 2 | never seen running |
| $B6F487-$B6F49F shoot_kong | 10 | never seen running |
| $B6F620-$B6F620 flap | 1 | ran in a play, not in a compared call |
| $B6F642-$B6F645 aim_at_kong | 2 | ran in a play, not in a compared call |
| $B6F668-$B6F66F aim_at_kong | 5 | never seen running |
| $B6F6A3-$B6F6A3 aim_x | 1 | ran in a play, not in a compared call |
| $B6F6C4-$B6F6DB aim_y | 13 | ran in a play, not in a compared call |
| $B6F7B5-$B6F7DA show_kongs | 17 | ran in a play, not in a compared call |
| $B6F7DB-$B6F7F5 show_animal | 13 | ran in a play, not in a compared call |
| $B6F7F6-$B6F855 hide_kongs | 37 | ran in a play, not in a compared call |
| $B6F856-$B6F874 hide_animal | 14 | 9 never seen running, the others not in a compared call |
| $B6F9C9-$B6F9E2 leave_room | 10 | never seen running |
| $B6FA2F-$B6FA5B show_bananas_owned | 17 | never seen running |
| $B6FCBA-$B6FCC9 stop_camera | 6 | ran in a play, not in a compared call |
| $B6FCFF-$B6FCFF put_barrel_ahead | 1 | never seen running |
| $B6FD22-$B6FD22 put_barrel_ahead | 1 | never seen running |
| $B6FD32-$B6FD34 put_barrel_ahead | 2 | never seen running |
| $B6FD95-$B6FDAF shorten_way | 12 | ran in a play, not in a compared call |
| $B89355-$B8936F find_language | 11 | never seen running |
| $B8974B-$B89762 restart_game | 10 | ran in a play, not in a compared call |
| $BCF09D-$BCF0A3 run_animation | 5 | never seen running |
| $BCF0BD-$BCF0C4 run_animation | 5 | never seen running |
| $BDF8F7-$BDF921 kind_14_quiet | 18 | never seen running |
| $BDF97E-$BDF98C kind_13_large | 6 | never seen running |
| $BDF994-$BDF9AC kind_7_early_without_tiles | 11 | ran in a play, not in a compared call |
| $BDF9C1-$BDF9C1 kind_11_later | 1 | never seen running |
| $BDFB09-$BDFB2D kind_16_at_height_without_tiles | 18 | ran in a play, not in a compared call |
| $BDFBD0-$BDFBDA kind_5_group | 5 | 3 never seen running, the others not in a compared call |
| $BDFC41-$BDFC41 make_one_of_group | 1 | never seen running |
| $BDFCDC-$BDFCEA make_one_of_group | 6 | never seen running |
| $BDFCFA-$BDFD1F kind_10_countdown | 17 | ran in a play, not in a compared call |
| $BDFD9D-$BDFDA0 event_weather_1 | 2 | ran in a play, not in a compared call |
| $BDFDA2-$BDFDA5 event_weather_2 | 2 | ran in a play, not in a compared call |
| $BDFE51-$BDFE52 kind_9_parts | 2 | never seen running |
| $BDFF2B-$BDFF30 watch_passages | 3 | ran in a play, not in a compared call |
| $BE8086-$BE8090 start_animation_of_animal | 6 | never seen running |
| $BE83F1-$BE8412 start_simple_animation | 18 | ran in a play, not in a compared call |
| $BE8414-$BE849A step_simple_animation | 71 | 42 never seen running, the others not in a compared call |
| $BE88FA-$BE8907 swim_now | 5 | never seen running |
| $BE8B16-$BE8B2D both_go_on | 10 | ran in a play, not in a compared call |
| $BE8B5A-$BE8B72 end_of_cheer | 9 | never seen running |
| $BE8CB6-$BE8CBC go_on_or_follow | 3 | never seen running |
| $BE8EEC-$BE8F05 put_barrel_down | 11 | ran in a play, not in a compared call |
| $BE9317-$BE933F on_listed_slope | 17 | ran in a play, not in a compared call |
| $BE9347-$BE934A on_listed_slope | 2 | ran in a play, not in a compared call |
| $BE9387-$BE93A1 on_listed_slope | 15 | ran in a play, not in a compared call |
| $BE93A5-$BE93AE on_listed_slope | 5 | ran in a play, not in a compared call |
| $BE94FD-$BE9500 roll_into_others | 2 | ran in a play, not in a compared call |
| $BE959F-$BE95A9 bubbles_de04 | 5 | 2 never seen running, the others not in a compared call |
| $BE96F7-$BE96FD fall_fast | 3 | never seen running |
| $BE9742-$BE974D bounce_on | 5 | never seen running |
| $BE97CD-$BE97D0 kong_goes_to_12 | 2 | never seen running |
| $BE980D-$BE9815 to_13 | 4 | never seen running |
| $BE993A-$BE993A lose_life_step | 1 | never seen running |
| $BE998B-$BE9992 kong_goes_to_0b | 3 | never seen running |
| $BE9D29-$BE9D2F others_wait | 3 | never seen running |
| $BE9DD2-$BE9DE7 swim_off_hurt | 8 | ran in a play, not in a compared call |
| $BE9FDD-$BE9FDD to_run | 1 | never seen running |
| $BEA692-$BEA6AC jump_away | 10 | ran in a play, not in a compared call |
| $BEA784-$BEA78B go_on_from_landing | 3 | never seen running |
| $BEA7B8-$BEA7C4 kongs_change_places | 5 | ran in a play, not in a compared call |
| $BEA7FD-$BEA80A rise_0700_with_sound_2 | 5 | ran in a play, not in a compared call |
| $BEA80B-$BEA818 rise_0800_with_sound | 5 | ran in a play, not in a compared call |
| $BEA8C4-$BEA8CA set_1E1D | 3 | ran in a play, not in a compared call |
| $BEA9E1-$BEA9E8 make_85d1 | 3 | never seen running |
| $BEACE0-$BEACE7 lie | 3 | never seen running |
| $BEACE9-$BEACF0 kong_goes_to_57 | 3 | ran in a play, not in a compared call |
| $BEAEA1-$BEAEA8 make_85ed | 3 | never seen running |
| $BEAED6-$BEAEE5 leap_forward | 7 | never seen running |
| $BEAEE8-$BEAEEE rise_0200_too | 3 | never seen running |
| $BEAEEF-$BEAEF5 rise_0400 | 3 | never seen running |
| $BEAEF6-$BEAF04 make_two_868b | 5 | never seen running |
| $BEB4F3-$BEB4FA kong_goes_to_0b_too | 3 | never seen running |
| $BEB6FF-$BEB71F thrown_up_2 | 12 | never seen running |
| $BEB720-$BEB726 fall_fast_2 | 3 | never seen running |
| $BEB91E-$BEB921 sound_10_if_seen | 2 | never seen running |
| $BEB966-$BEB975 set_way_0400 | 7 | never seen running |
| $BEB97F-$BEB982 goes_to_0f6 | 2 | never seen running |
| $BEBB66-$BEBB6D rider_goes_to_3f | 3 | ran in a play, not in a compared call |
| $BEBBE2-$BEBBE5 goes_to_03e | 2 | ran in a play, not in a compared call |
| $BEBBFF-$BEBC05 sets_swordfish | 3 | ran in a play, not in a compared call |
| $BEBC06-$BEBC16 protect_a_little | 7 | ran in a play, not in a compared call |
| $BEBC17-$BEBC38 begin_thrust | 13 | ran in a play, not in a compared call |
| $BEBC70-$BEBC70 rise_when_on_ground | 1 | ran in a play, not in a compared call |
| $BEBCB6-$BEBCFB ride_into_others | 28 | never seen running |
| $BEBDCC-$BEBDCF ride_running | 2 | ran in a play, not in a compared call |
| $BEBDFF-$BEBE02 dust_of_rambi | 2 | ran in a play, not in a compared call |
| $BEBE0F-$BEBE24 dust_of_expresso | 9 | ran in a play, not in a compared call |
| $BEBEF2-$BEBEFE begin_mounting | 5 | never seen running |
| $BEC34D-$BEC35C set_way_0400_2 | 7 | never seen running |
| $BEC864-$BEC873 set_way_0400_3 | 7 | never seen running |
| $BECAB0-$BECAB9 land_on_animal_when_touching | 5 | ran in a play, not in a compared call |
| $BECC97-$BECC97 next_18c | 1 | ran in a play, not in a compared call |
| $BECE33-$BECE3C walk_on_with_0ed | 4 | never seen running |
| $BED057-$BED05E make_8971 | 3 | ran in a play, not in a compared call |
| $BED064-$BED08B let_out | 16 | never seen running |
| $BED098-$BED0AF let_out | 8 | never seen running |
| $BED1C3-$BED1D5 next_by_state_4 | 7 | 2 never seen running, the others not in a compared call |
| $BED241-$BED241 throw_up | 1 | never seen running |
| $BED262-$BED262 throw_up | 1 | never seen running |
| $BED4BB-$BED4C4 make_partner | 5 | never seen running |
| $BEDAD7-$BEDADA goes_to_148 | 2 | ran in a play, not in a compared call |
| $BEDCA8-$BEDCAB set_state_0 | 2 | never seen running |
| $BEDE69-$BEDE6C take_missile | 2 | ran in a play, not in a compared call |
| $BEDE72-$BEDE72 throw_missile | 1 | never seen running |
| $BEDF4F-$BEDF61 turn_with_16b | 9 | never seen running |
| $BEDF86-$BEDF92 turned_to_16a | 5 | never seen running |
| $BEE0E8-$BEE0FA turn_with_173 | 9 | ran in a play, not in a compared call |
| $BEE11F-$BEE12B turned_to_172 | 5 | ran in a play, not in a compared call |
| $BEE34A-$BEE34D shake_if_seen | 2 | ran in a play, not in a compared call |
| $BEE3C1-$BEE3CD next_188_when_set | 6 | ran in a play, not in a compared call |
| $BEE3D1-$BEE3E6 harmless_again | 8 | ran in a play, not in a compared call |
| $BEE3F9-$BEE3FC turn_with_187 | 2 | ran in a play, not in a compared call |
| $BEE5D9-$BEE5DC turn_like_kong | 2 | ran in a play, not in a compared call |
| $BEE600-$BEE603 goes_to_192 | 2 | ran in a play, not in a compared call |
| $BEE768-$BEE77C make_f8c5_in_state_4 | 7 | ran in a play, not in a compared call |
| $BEE789-$BEE793 jump_again | 4 | ran in a play, not in a compared call |
| $BEEB36-$BEEB40 make_fde1 | 4 | ran in a play, not in a compared call |
| $BEEE51-$BEEE5B make_fd07 | 4 | ran in a play, not in a compared call |
| $BEEE66-$BEEE69 goes_to_1a6 | 2 | ran in a play, not in a compared call |
| $BEEEA9-$BEEEBD time_by_part | 10 | ran in a play, not in a compared call |
| $BEEEBE-$BEEEE1 remove_part | 15 | ran in a play, not in a compared call |
| $BEEF38-$BEEF3B land_with_owner | 2 | ran in a play, not in a compared call |
| $BF88B8-$BF8952 mount | 58 | 41 never seen running, the others not in a compared call |
| $BF8D60-$BF8D60 state_tossed | 1 | never seen running |
| $BF8D6F-$BF8D6F state_8 | 1 | never seen running |
| $BF8E0A-$BF8E0A state_take_over | 1 | ran in a play, not in a compared call |
| $BF8EEC-$BF8FA6 state_take_over | 73 | 18 never seen running, the others not in a compared call |
| $BF9043-$BF9043 state_roll_start | 1 | ran in a play, not in a compared call |
| $BF909B-$BF90B3 state_ride | 9 | ran in a play, not in a compared call |
| $BF912C-$BF9168 animal_hits | 24 | never seen running |
| $BF92F1-$BF92F8 walk_animation | 3 | never seen running |
| $BF9359-$BF9359 state_float | 1 | never seen running |
| $BF9890-$BF9890 state_held_51 | 1 | never seen running |
| $BF98C9-$BF98D7 sword_touches | 7 | never seen running |
| $BF98E5-$BF98FD thrust | 10 | ran in a play, not in a compared call |
| $BF9933-$BF9936 end_walk_in | 2 | ran in a play, not in a compared call |
| $BF9A28-$BF9A3D follow_rope | 10 | never seen running |
| $BF9A50-$BF9A50 follow_rope | 1 | never seen running |
| $BF9BC8-$BF9BC8 state_fallen | 1 | never seen running |
| $BF9BF6-$BF9BFD swim_animation | 3 | never seen running |
| $BF9C23-$BF9C32 state_exit_slow_walk | 6 | never seen running |
| $BF9C7D-$BF9C7D state_left_51 | 1 | never seen running |
| $BF9CFB-$BF9CFB state_won_nothing | 1 | never seen running |
| $BF9E2F-$BF9E37 state_swim_thrown | 4 | never seen running |
| $BF9E51-$BF9E51 state_swim_dying | 1 | never seen running |
| $BF9E76-$BF9E94 state_thrust | 11 | ran in a play, not in a compared call |
| $BF9EA5-$BF9ED6 sword_hits | 20 | never seen running |
| $BF9FD3-$BF9FDD state_wait_start | 5 | never seen running |
| $BF9FE1-$BF9FEA state_wait_start | 4 | never seen running |
| $BFA04F-$BFA059 state_swim_wait_start | 5 | never seen running |
| $BFA05D-$BFA066 state_swim_wait_start | 4 | never seen running |
| $BFA197-$BFA19A lose_ground | 2 | never seen running |
| $BFA326-$BFA35B lose_animal | 19 | never seen running |
| $BFA3EE-$BFA3EE be_hit_swimming | 1 | never seen running |
| $BFA3F9-$BFA41F be_hit_swimming | 14 | ran in a play, not in a compared call |
| $BFAD86-$BFAD91 swim_with_ground | 6 | ran in a play, not in a compared call |
| $BFADA2-$BFADA2 swim_with_ground | 1 | never seen running |
| $BFB2EA-$BFB2EA run_buttons | 1 | never seen running |
| $BFB5D5-$BFB5DA walking_speed | 3 | ran in a play, not in a compared call |
| $BFB906-$BFB925 get_off | 11 | never seen running |
| $BFBB23-$BFBB23 jump_off_rope | 1 | never seen running |
| $BFBC0A-$BFBC0A swim_stroke | 1 | ran in a play, not in a compared call |
| $BFBCB0-$BFBCB3 press_thrust | 2 | ran in a play, not in a compared call |
| $BFC023-$BFC023 change_places | 1 | ran in a play, not in a compared call |
| $BFC153-$BFC18F change_places | 23 | ran in a play, not in a compared call |
| $BFC6B0-$BFC6BF run_shown_only | 7 | never seen running |
| $BFC71D-$BFC721 run_plain_mover | 2 | never seen running |
| $BFC7AF-$BFC7B2 strike_kong_far | 2 | ran in a play, not in a compared call |
| $BFC7DD-$BFC7DD hurt_unless_from_barrel | 1 | ran in a play, not in a compared call |
| $BFCDF7-$BFCE72 take_message_held | 45 | 9 never seen running, the others not in a compared call |
| $BFD36B-$BFD36E hit_enemies | 2 | never seen running |
| $BFD3A7-$BFD3AA hit_kong | 2 | ran in a play, not in a compared call |
| $BFD3CC-$BFD3CD new_wall | 2 | never seen running |
| $BFD8ED-$BFD8ED fly_to_counter | 1 | ran in a play, not in a compared call |
| $BFD90B-$BFD90B fly_to_counter | 1 | never seen running |
| $BFD93B-$BFD93C fly_to_counter | 2 | never seen running |
| $BFD946-$BFD952 drop_and_land | 5 | ran in a play, not in a compared call |
| $BFD9BC-$BFD9E8 run_exit_51 | 17 | never seen running |
| $BFDA24-$BFDA3B run_doorway | 11 | never seen running |
| $BFDB5A-$BFDB5D direction_from_other_far | 2 | never seen running |
| $BFDBC3-$BFDC75 direction_from_other | 91 | never seen running |
| $BFF87E-$BFF8AF give_way | 24 | 1 never seen running, the others not in a compared call |
| $BFF90D-$BFF92D gone_far_enough | 17 | 4 never seen running, the others not in a compared call |
| $BFFB2D-$BFFB30 sound_of_defeat | 2 | never seen running |
| $BFFB3C-$BFFB3F sound_of_defeat | 2 | never seen running |
| $BFFB46-$BFFB4E sound_of_defeat | 4 | ran in a play, not in a compared call |
| $BFFD71-$BFFD8B effect_asked_for | 12 | ran in a play, not in a compared call |
