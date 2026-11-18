/* Generated from decompiled/ram.inc: RAM variables at their fixed offsets in ram[]. */
	.bss
	.globl	ram
	.p2align	6
ram:
	.space	0x10000

	.globl	syndicates
	.set	syndicates, ram + 0x050e
	.globl	team_rec
	.set	team_rec, ram + 0x052a
	.globl	team_slots
	.set	team_slots, ram + 0x052a
	.globl	funds
	.set	funds, ram + 0x052c
	.globl	day_ticks
	.set	day_ticks, ram + 0x0530
	.globl	day
	.set	day, ram + 0x0534
	.globl	year
	.set	year, ram + 0x0536
	.globl	player_colour
	.set	player_colour, ram + 0x053b
	.globl	view_cell_x
	.set	view_cell_x, ram + 0x0888
	.globl	view_cell_y
	.set	view_cell_y, ram + 0x088a
	.globl	rng_seed
	.set	rng_seed, ram + 0x088c
	.globl	reaction_cursor
	.set	reaction_cursor, ram + 0x088e
	.globl	grid
	.set	grid, ram + 0x0a12
	.globl	screen_state
	.set	screen_state, ram + 0x48ac
	.globl	screen_state_shown
	.set	screen_state_shown, ram + 0x48ae
	.globl	sel_agent
	.set	sel_agent, ram + 0x48b0
	.globl	sel_agent_ok
	.set	sel_agent_ok, ram + 0x48b2
	.globl	list_sel
	.set	list_sel, ram + 0x48b4
	.globl	list_count
	.set	list_count, ram + 0x48b6
	.globl	slot_sel
	.set	slot_sel, ram + 0x48b8
	.globl	can_start
	.set	can_start, ram + 0x48ba
	.globl	menu_focus
	.set	menu_focus, ram + 0x48bb
	.globl	focus_bar
	.set	focus_bar, ram + 0x48bc
	.globl	focus_info
	.set	focus_info, ram + 0x48bd
	.globl	focus_list
	.set	focus_list, ram + 0x48be
	.globl	body_shown
	.set	body_shown, ram + 0x48c0
	.globl	body_wanted
	.set	body_wanted, ram + 0x48c2
	.globl	portrait_shown
	.set	portrait_shown, ram + 0x48c4
	.globl	weapon_icon_shown
	.set	weapon_icon_shown, ram + 0x48c8
	.globl	pass_cx
	.set	pass_cx, ram + 0x48d0
	.globl	pass_cy
	.set	pass_cy, ram + 0x48d2
	.globl	pass_char
	.set	pass_char, ram + 0x48d4
	.globl	pass_wait
	.set	pass_wait, ram + 0x48d5
	.globl	passcode
	.set	passcode, ram + 0x48d6
	.globl	passcode_valid
	.set	passcode_valid, ram + 0x48eb
	.globl	pass_bits
	.set	pass_bits, ram + 0x48ec
	.globl	keep_screen
	.set	keep_screen, ram + 0x48f7
	.globl	movie_frame
	.set	movie_frame, ram + 0x4922
	.globl	terr_colors
	.set	terr_colors, ram + 0x494c
	.globl	objects
	.set	objects, ram + 0x5392
	.globl	agents
	.set	agents, ram + 0x5394
	.globl	ram_7000
	.set	ram_7000, ram + 0x7000
	.globl	vehicles
	.set	vehicles, ram + 0x7f94
	.globl	statics
	.set	statics, ram + 0x8494
	.globl	items
	.set	items, ram + 0x87d4
	.globl	effect_pool
	.set	effect_pool, ram + 0x98d4
	.globl	route_nodes
	.set	route_nodes, ram + 0x9fd4
	.globl	route_list
	.set	route_list, ram + 0xa7d4
	.globl	ram_A7D6
	.set	ram_A7D6, ram + 0xa7d6
	.globl	ram_A7DA
	.set	ram_A7DA, ram + 0xa7da
	.globl	triggers
	.set	triggers, ram + 0xa7dc
	.globl	scroll_dx
	.set	scroll_dx, ram + 0xa85c
	.globl	wind_dx
	.set	wind_dx, ram + 0xa85c
	.globl	scroll_dy
	.set	scroll_dy, ram + 0xa85e
	.globl	wind_dy
	.set	wind_dy, ram + 0xa85e
	.globl	ram_A860
	.set	ram_A860, ram + 0xa860
	.globl	ram_A862
	.set	ram_A862, ram + 0xa862
	.globl	wind_speed
	.set	wind_speed, ram + 0xa863
	.globl	wind_dir
	.set	wind_dir, ram + 0xa864
	.globl	ram_A865
	.set	ram_A865, ram + 0xa865
	.globl	ram_A866
	.set	ram_A866, ram + 0xa866
	.globl	ram_A867
	.set	ram_A867, ram + 0xa867
	.globl	ram_A86A
	.set	ram_A86A, ram + 0xa86a
	.globl	scroll_min_x
	.set	scroll_min_x, ram + 0xa86c
	.globl	scroll_min_y
	.set	scroll_min_y, ram + 0xa86e
	.globl	scroll_max_x
	.set	scroll_max_x, ram + 0xa870
	.globl	scroll_max_y
	.set	scroll_max_y, ram + 0xa872
	.globl	map_min_x
	.set	map_min_x, ram + 0xa874
	.globl	map_min_y
	.set	map_min_y, ram + 0xa876
	.globl	map_max_x
	.set	map_max_x, ram + 0xa878
	.globl	map_max_y
	.set	map_max_y, ram + 0xa87a
	.globl	objectives
	.set	objectives, ram + 0xa87c
	.globl	mission_ram_end
	.set	mission_ram_end, ram + 0xa8dc
	.globl	follower_count
	.set	follower_count, ram + 0xa968
	.globl	training_step
	.set	training_step, ram + 0xa96e
	.globl	language
	.set	language, ram + 0xa97e
	.globl	terr_taken
	.set	terr_taken, ram + 0xa984
	.globl	ram_A99C
	.set	ram_A99C, ram + 0xa99c
	.globl	ram_A99E
	.set	ram_A99E, ram + 0xa99e
	.globl	probe_x
	.set	probe_x, ram + 0xa9a6
	.globl	probe_y
	.set	probe_y, ram + 0xa9a8
	.globl	step_mul
	.set	step_mul, ram + 0xa9aa
	.globl	mission_idx
	.set	mission_idx, ram + 0xa9ac
	.globl	cheat_all_missions
	.set	cheat_all_missions, ram + 0xa9b4
	.globl	reaction_timer
	.set	reaction_timer, ram + 0xa9b5
	.globl	hud_msg
	.set	hud_msg, ram + 0xa9be
	.globl	choice_held
	.set	choice_held, ram + 0xa9bf
	.globl	frame_picked
	.set	frame_picked, ram + 0xa9c4
	.globl	cheat_funds
	.set	cheat_funds, ram + 0xa9cc
	.globl	cheat_clock
	.set	cheat_clock, ram + 0xa9ce
	.globl	ram_A9D0
	.set	ram_A9D0, ram + 0xa9d0
	.globl	mission_territory
	.set	mission_territory, ram + 0xa9d6
	.globl	mission_over
	.set	mission_over, ram + 0xa9d8
	.globl	double_speed
	.set	double_speed, ram + 0xa9db
	.globl	ram_A9DE
	.set	ram_A9DE, ram + 0xa9de
	.globl	ram_A9E0
	.set	ram_A9E0, ram + 0xa9e0
	.globl	heading_x
	.set	heading_x, ram + 0xa9e8
	.globl	heading_y
	.set	heading_y, ram + 0xa9ea
	.globl	ram_A9F8
	.set	ram_A9F8, ram + 0xa9f8
	.globl	ram_A9FC
	.set	ram_A9FC, ram + 0xa9fc
	.globl	ram_AA04
	.set	ram_AA04, ram + 0xaa04
	.globl	ram_AC48
	.set	ram_AC48, ram + 0xac48
	.globl	ram_AC52
	.set	ram_AC52, ram + 0xac52
	.globl	ram_AD5C
	.set	ram_AD5C, ram + 0xad5c
	.globl	ram_AE9E
	.set	ram_AE9E, ram + 0xae9e
	.globl	ram_AEA0
	.set	ram_AEA0, ram + 0xaea0
	.globl	msg_time
	.set	msg_time, ram + 0xaeb2
	.globl	ram_AEB4
	.set	ram_AEB4, ram + 0xaeb4
	.globl	map_sel
	.set	map_sel, ram + 0xaeb8
	.globl	ram_AEBA
	.set	ram_AEBA, ram + 0xaeba
	.globl	sel_list
	.set	sel_list, ram + 0xaec2
	.globl	ram_B0D2
	.set	ram_B0D2, ram + 0xb0d2
	.globl	territories
	.set	territories, ram + 0xb0d4
	.globl	terr_owner
	.set	terr_owner, ram + 0xb0d6
	.globl	weapon_research
	.set	weapon_research, ram + 0xb2c8
	.globl	ram_B2F2
	.set	ram_B2F2, ram + 0xb2f2
	.globl	mod_research
	.set	mod_research, ram + 0xb2f6
	.globl	mission_score
	.set	mission_score, ram + 0xb31c
	.globl	civilian_kills
	.set	civilian_kills, ram + 0xb320
	.globl	enforcer_kills
	.set	enforcer_kills, ram + 0xb321
	.globl	guard_kills
	.set	guard_kills, ram + 0xb322
	.globl	other_kills
	.set	other_kills, ram + 0xb323
	.globl	enemy_kills
	.set	enemy_kills, ram + 0xb324
	.globl	spare_kills
	.set	spare_kills, ram + 0xb325
	.globl	friendly_kills
	.set	friendly_kills, ram + 0xb326
	.globl	new_agents
	.set	new_agents, ram + 0xb327
	.globl	game_flags
	.set	game_flags, ram + 0xb328
	.globl	persuaded
	.set	persuaded, ram + 0xb329
	.globl	shots_hit
	.set	shots_hit, ram + 0xb32a
	.globl	shots_fired
	.set	shots_fired, ram + 0xb32e
	.globl	mission_time
	.set	mission_time, ram + 0xb332
	.globl	ram_B342
	.set	ram_B342, ram + 0xb342
	.globl	weapon_avail
	.set	weapon_avail, ram + 0xb344
	.globl	debug_capture
	.set	debug_capture, ram + 0xb35e
	.globl	squad_size
	.set	squad_size, ram + 0xb374
	.globl	ram_B376
	.set	ram_B376, ram + 0xb376
	.globl	ram_B37A
	.set	ram_B37A, ram + 0xb37a
	.globl	view_x
	.set	view_x, ram + 0xb388
	.globl	view_y
	.set	view_y, ram + 0xb38a
	.globl	ram_B38C
	.set	ram_B38C, ram + 0xb38c
	.globl	message_buf
	.set	message_buf, ram + 0xb38e
	.globl	music_on
	.set	music_on, ram + 0xb3b4
	.globl	ram_B3B6
	.set	ram_B3B6, ram + 0xb3b6
	.globl	research
	.set	research, ram + 0xb3bc
	.globl	research_mode
	.set	research_mode, ram + 0xb3bd
	.globl	research_id
	.set	research_id, ram + 0xb3be
	.globl	research_funds
	.set	research_funds, ram + 0xb3c0
	.globl	research_cost
	.set	research_cost, ram + 0xb3c4
	.globl	research_graph
	.set	research_graph, ram + 0xb3c6
	.globl	last_hour
	.set	last_hour, ram + 0xb5a7
	.globl	training_timer
	.set	training_timer, ram + 0xb5ae
	.globl	avoid_used
	.set	avoid_used, ram + 0xb5b4
	.globl	ram_B5BA
	.set	ram_B5BA, ram + 0xb5ba
	.globl	fire_range
	.set	fire_range, ram + 0xb5bc
	.globl	ram_B5C8
	.set	ram_B5C8, ram + 0xb5c8
	.globl	end_timer
	.set	end_timer, ram + 0xb5ca
	.globl	ram_B5CC
	.set	ram_B5CC, ram + 0xb5cc
	.globl	sel_count
	.set	sel_count, ram + 0xb5d4
	.globl	ram_B5D8
	.set	ram_B5D8, ram + 0xb5d8
	.globl	ram_B5DA
	.set	ram_B5DA, ram + 0xb5da
	.globl	cur_mission
	.set	cur_mission, ram + 0xb5de
	.globl	ram_B5E0
	.set	ram_B5E0, ram + 0xb5e0
	.globl	ram_B5E6
	.set	ram_B5E6, ram + 0xb5e6
	.globl	ram_B5E8
	.set	ram_B5E8, ram + 0xb5e8
	.globl	demo_pos
	.set	demo_pos, ram + 0xb5ea
	.globl	ram_B5EC
	.set	ram_B5EC, ram + 0xb5ec
	.globl	squad
	.set	squad, ram + 0xb5f2
	.globl	debug_own_all
	.set	debug_own_all, ram + 0xb5f6
	.globl	ram_B5F8
	.set	ram_B5F8, ram + 0xb5f8
	.globl	objective_msg
	.set	objective_msg, ram + 0xb5fa
	.globl	ram_B600
	.set	ram_B600, ram + 0xb600
	.globl	_iob
	.set	_iob, ram + 0xb620
	.globl	refresh_hz
	.set	refresh_hz, ram + 0xcba4
	.globl	is_pal
	.set	is_pal, ram + 0xcba6
	.globl	vbl_refresh
	.set	vbl_refresh, ram + 0xcba9
	.globl	vbl_count
	.set	vbl_count, ram + 0xcbaa
	.globl	anim_ticks
	.set	anim_ticks, ram + 0xcbac
	.globl	ntsc_cycle
	.set	ntsc_cycle, ram + 0xcbaf
	.globl	cur_track
	.set	cur_track, ram + 0xcbb2
	.globl	palette
	.set	palette, ram + 0xcbc6
	.globl	vscroll_b
	.set	vscroll_b, ram + 0xcc56
	.globl	pad_new
	.set	pad_new, ram + 0xcd38
	.globl	pad_dir
	.set	pad_dir, ram + 0xcd3a
	.globl	pad2_new
	.set	pad2_new, ram + 0xcd3c
	.globl	pad2_dir
	.set	pad2_dir, ram + 0xcd3e
	.globl	abort_flag
	.set	abort_flag, ram + 0xcd40
	.globl	btn_a
	.set	btn_a, ram + 0xcd41
	.globl	btn_b
	.set	btn_b, ram + 0xcd42
	.globl	btn_c
	.set	btn_c, ram + 0xcd43
	.globl	pad2_start
	.set	pad2_start, ram + 0xcd44
	.globl	start_latch
	.set	start_latch, ram + 0xcd48
	.globl	a_latch
	.set	a_latch, ram + 0xcd49
	.globl	b_latch
	.set	b_latch, ram + 0xcd4a
	.globl	c_latch
	.set	c_latch, ram + 0xcd4b
	.globl	pad2_start_latch
	.set	pad2_start_latch, ram + 0xcd4c
	.globl	pad2_c_latch
	.set	pad2_c_latch, ram + 0xcd4f
	.globl	clock
	.set	clock, ram + 0xcd50
	.globl	frame_ticks
	.set	frame_ticks, ram + 0xcd54
	.globl	text_y
	.set	text_y, ram + 0xcd60
	.globl	frame_time
	.set	frame_time, ram + 0xcd88
	.globl	game_frame
	.set	game_frame, ram + 0xcd8a
	.globl	vbl_last
	.set	vbl_last, ram + 0xcd8c
	.globl	frame_wait
	.set	frame_wait, ram + 0xcd8e
	.globl	two_players
	.set	two_players, ram + 0xcd90
	.globl	squad_max
	.set	squad_max, ram + 0xcd92
	.globl	prev_screen
	.set	prev_screen, ram + 0xcd94
	.globl	cur_screen
	.set	cur_screen, ram + 0xcd95
	.globl	strategy_sel
	.set	strategy_sel, ram + 0xcd96
	.globl	free_effects
	.set	free_effects, ram + 0xcda0
	.globl	cam_x
	.set	cam_x, ram + 0xcda2
	.globl	cam_y
	.set	cam_y, ram + 0xcda4
	.globl	scroll_busy
	.set	scroll_busy, ram + 0xcdba
	.globl	cam_min_x
	.set	cam_min_x, ram + 0xcdc6
	.globl	cam_min_y
	.set	cam_min_y, ram + 0xcdc8
	.globl	cam_max_x
	.set	cam_max_x, ram + 0xcdca
	.globl	cam_max_y
	.set	cam_max_y, ram + 0xcdcc
	.globl	draw_buf_ofs
	.set	draw_buf_ofs, ram + 0xcdd0
	.globl	agent_draw
	.set	agent_draw, ram + 0xcdd6
	.globl	map_tiles
	.set	map_tiles, ram + 0xcf9e
	.globl	map_packed
	.set	map_packed, ram + 0xcfa2
	.globl	map_blocks
	.set	map_blocks, ram + 0xcfa6
	.globl	map_palette
	.set	map_palette, ram + 0xcfaa
	.globl	scenery_id
	.set	scenery_id, ram + 0xcfac
	.globl	map_buf
	.set	map_buf, ram + 0xcfb2
	.globl	tile_map
	.set	tile_map, ram + 0xf3b2
	.globl	mission_packed
	.set	mission_packed, ram + 0xf3b6
	.globl	panel_words
	.set	panel_words, ram + 0xf65e
	.globl	panel_slots
	.set	panel_slots, ram + 0xf65e
	.globl	hud_pointer
	.set	hud_pointer, ram + 0xf680
	.globl	hud_near
	.set	hud_near, ram + 0xf682
	.globl	objective_pos
	.set	objective_pos, ram + 0xf684
	.globl	message_dirty
	.set	message_dirty, ram + 0xf688
	.globl	combat_music
	.set	combat_music, ram + 0xf68a
	.globl	pad_lock
	.set	pad_lock, ram + 0xf68c
	.globl	group_mode
	.set	group_mode, ram + 0xf68f
	.globl	pad2_lock
	.set	pad2_lock, ram + 0xf690
	.globl	pad2_group_mode
	.set	pad2_group_mode, ram + 0xf693
	.globl	group_speed
	.set	group_speed, ram + 0xf6b4
	.globl	pad2_group_speed
	.set	pad2_group_speed, ram + 0xf6b5
	.globl	cursor
	.set	cursor, ram + 0xf740
	.globl	cursor_x
	.set	cursor_x, ram + 0xf740
	.globl	cursor_y
	.set	cursor_y, ram + 0xf742
	.globl	ram_start
	.set	ram_start, ram + 0x0000
	.globl	usp_top
	.set	usp_top, ram + 0x0400
	.globl	exit_sp
	.set	exit_sp, ram + 0x0500
	.globl	boot_ptr
	.set	boot_ptr, ram + 0x0504
	.globl	boot_val
	.set	boot_val, ram + 0x0508
	.globl	boot_vars
	.set	boot_vars, ram + 0x050c
	.globl	menu_buf
	.set	menu_buf, ram + 0x31c0
	.globl	tile_buf
	.set	tile_buf, ram + 0x3212
	.globl	line_map
	.set	line_map, ram + 0x3262
	.globl	tile_buf2
	.set	tile_buf2, ram + 0x3a12
	.globl	line_attr
	.set	line_attr, ram + 0x4212
	.globl	line_next
	.set	line_next, ram + 0x4214
	.globl	line_cells
	.set	line_cells, ram + 0x4216
	.globl	line_tiles
	.set	line_tiles, ram + 0x48a6
	.globl	line_count
	.set	line_count, ram + 0x48aa
	.globl	portrait_wanted
	.set	portrait_wanted, ram + 0x48c6
	.globl	weapon_icon_wanted
	.set	weapon_icon_wanted, ram + 0x48ca
	.globl	panel_attr
	.set	panel_attr, ram + 0x48cc
	.globl	gfx_tile
	.set	gfx_tile, ram + 0x48ce
	.globl	pal_buf
	.set	pal_buf, ram + 0x48f8
	.globl	screen_tile_base
	.set	screen_tile_base, ram + 0x4918
	.globl	map_icon_state
	.set	map_icon_state, ram + 0x491a
	.globl	movie_ptr
	.set	movie_ptr, ram + 0x491a
	.globl	movie_end
	.set	movie_end, ram + 0x491e
	.globl	intro_buf
	.set	intro_buf, ram + 0x4924
	.globl	double_move
	.set	double_move, ram + 0xa9dc
	.globl	sprite_len
	.set	sprite_len, ram + 0xb672
	.globl	sprite_list
	.set	sprite_list, ram + 0xb674
	.globl	vram_queue
	.set	vram_queue, ram + 0xb8f4
	.globl	script_buf
	.set	script_buf, ram + 0xbb86
	.globl	vbl_wait
	.set	vbl_wait, ram + 0xcba8
	.globl	ntsc_step
	.set	ntsc_step, ram + 0xcbae
	.globl	snd_busy
	.set	snd_busy, ram + 0xcbb0
	.globl	vdp_busy
	.set	vdp_busy, ram + 0xcbb1
	.globl	saved_track
	.set	saved_track, ram + 0xcbb4
	.globl	pal_src
	.set	pal_src, ram + 0xcbb6
	.globl	vdp_planes
	.set	vdp_planes, ram + 0xcc46
	.globl	vdp_window
	.set	vdp_window, ram + 0xcc4a
	.globl	plane_a_attr
	.set	plane_a_attr, ram + 0xcc4c
	.globl	plane_b_attr
	.set	plane_b_attr, ram + 0xcc4e
	.globl	hscroll_a
	.set	hscroll_a, ram + 0xcc50
	.globl	hscroll_b
	.set	hscroll_b, ram + 0xcc52
	.globl	vscroll_a
	.set	vscroll_a, ram + 0xcc54
	.globl	plane_size
	.set	plane_size, ram + 0xcc58
	.globl	plane_pitch
	.set	plane_pitch, ram + 0xcc5a
	.globl	vram_next
	.set	vram_next, ram + 0xcc5c
	.globl	dma_cmd
	.set	dma_cmd, ram + 0xcc60
	.globl	vdp_queue_end
	.set	vdp_queue_end, ram + 0xcc6e
	.globl	pad2_btn_a
	.set	pad2_btn_a, ram + 0xcd45
	.globl	pad2_btn_b
	.set	pad2_btn_b, ram + 0xcd46
	.globl	pad2_btn_c
	.set	pad2_btn_c, ram + 0xcd47
	.globl	hint_count
	.set	hint_count, ram + 0xcd55
	.globl	text_col
	.set	text_col, ram + 0xcd56
	.globl	text_row
	.set	text_row, ram + 0xcd58
	.globl	text_ptr
	.set	text_ptr, ram + 0xcd5a
	.globl	text_x
	.set	text_x, ram + 0xcd5e
	.globl	text_left
	.set	text_left, ram + 0xcd62
	.globl	mission_tiles
	.set	mission_tiles, ram + 0xcd98
	.globl	view_org_x
	.set	view_org_x, ram + 0xcda6
	.globl	view_org_y
	.set	view_org_y, ram + 0xcda8
	.globl	scroll_prev
	.set	scroll_prev, ram + 0xcdaa
	.globl	map_scroll_x
	.set	map_scroll_x, ram + 0xcdae
	.globl	map_scroll_y
	.set	map_scroll_y, ram + 0xcdb0
	.globl	map_last_x
	.set	map_last_x, ram + 0xcdb2
	.globl	map_last_y
	.set	map_last_y, ram + 0xcdb4
	.globl	scroll_step
	.set	scroll_step, ram + 0xcdb6
	.globl	scroll_pending
	.set	scroll_pending, ram + 0xcdbc
	.globl	scroll_delta
	.set	scroll_delta, ram + 0xcdc0
	.globl	scroll_frames
	.set	scroll_frames, ram + 0xcdc4
	.globl	scroll_on
	.set	scroll_on, ram + 0xcdce
	.globl	scroll_moved
	.set	scroll_moved, ram + 0xcdcf
	.globl	draw_buf_a
	.set	draw_buf_a, ram + 0xcdd2
	.globl	draw_buf_b
	.set	draw_buf_b, ram + 0xcdd4
	.globl	fixed_sprite_len
	.set	fixed_sprite_len, ram + 0xcf96
	.globl	scroll_sprite_len
	.set	scroll_sprite_len, ram + 0xcf98
	.globl	scenery_data
	.set	scenery_data, ram + 0xcf9a
	.globl	draw_hscroll
	.set	draw_hscroll, ram + 0xcfae
	.globl	draw_vscroll
	.set	draw_vscroll, ram + 0xcfb0
	.globl	scenery_scripts
	.set	scenery_scripts, ram + 0xf3ba
	.globl	anim1_time
	.set	anim1_time, ram + 0xf4bc
	.globl	anim1_frame
	.set	anim1_frame, ram + 0xf4be
	.globl	anim1_pal
	.set	anim1_pal, ram + 0xf4c0
	.globl	anim1_pal2
	.set	anim1_pal2, ram + 0xf4c4
	.globl	anim2_time
	.set	anim2_time, ram + 0xf4c8
	.globl	anim2_frame
	.set	anim2_frame, ram + 0xf4ca
	.globl	anim2_data
	.set	anim2_data, ram + 0xf4cc
	.globl	scanner_x
	.set	scanner_x, ram + 0xf4d4
	.globl	scanner_y
	.set	scanner_y, ram + 0xf4d6
	.globl	scanner_dx
	.set	scanner_dx, ram + 0xf4d8
	.globl	scanner_dy
	.set	scanner_dy, ram + 0xf4da
	.globl	scanner_busy
	.set	scanner_busy, ram + 0xf4dc
	.globl	scanner_buf
	.set	scanner_buf, ram + 0xf4de
	.globl	panel_phase
	.set	panel_phase, ram + 0xf67e
	.globl	marker_on
	.set	marker_on, ram + 0xf68e
	.globl	pad2_marker_on
	.set	pad2_marker_on, ram + 0xf692
	.globl	marker_target
	.set	marker_target, ram + 0xf694
	.globl	pad2_marker_target
	.set	pad2_marker_target, ram + 0xf698
	.globl	marker_range
	.set	marker_range, ram + 0xf69c
	.globl	pad2_marker_range
	.set	pad2_marker_range, ram + 0xf6a0
	.globl	last_weapon
	.set	last_weapon, ram + 0xf6b6
	.globl	onscreen_mask
	.set	onscreen_mask, ram + 0xf6be
	.globl	onscreen_room
	.set	onscreen_room, ram + 0xf6c0
	.globl	onscreen_list
	.set	onscreen_list, ram + 0xf6c2
	.globl	item_sprite_count
	.set	item_sprite_count, ram + 0xf73c
	.globl	mission_tile_attr
	.set	mission_tile_attr, ram + 0xf73e
	.globl	sound_req
	.set	sound_req, ram + 0xf744
	.globl	sound_req_prio
	.set	sound_req_prio, ram + 0xf745
	.globl	snd_state
	.set	snd_state, ram + 0xf746
	.globl	font_states
	.set	font_states, ram + 0xcd64
	.globl	vdp_queue
	.set	vdp_queue, ram + 0xcc70
	.globl	ram_CD86
	.set	ram_CD86, ram + 0xcd86
	.section	.note.GNU-stack,"",@progbits
