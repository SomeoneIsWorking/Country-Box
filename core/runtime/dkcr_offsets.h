// Country-Box: the main+ offsets and object layouts Returns HD's PC options screen and tools use, per game version (1.0.0 and 1.1.0).
// Both tables come from the two mains and their global-metadata.dat (tools/rhd110/): every function was matched by its IL2CPP
// type, name, parameter count and parameter names (the methods' code pointers come from the code-gen module tables, whose
// per-module counts agree with the metadata), and the field offsets come from the metadata registration's field-offset
// tables. The 1.0.0 column reproduces every constant this code had before (function starts, field and static offsets). The
// four class/barrier addresses were read from the code (get_IsInputEnabled, LevelInfoFindByNameHash, the GC write barrier
// inlined in UIPanelsController.GetAndInitializeChildPanels). Nothing here is game data: addresses and offsets only.
#pragma once
#include <stdint.h>

#include "host.h"

typedef struct {
    uint64_t off_opt_initialize;
    uint64_t off_opt_act_options;   // OptionsUIController.ActivateOptionsPanel()
    uint64_t off_opt_act_options_forced;   // OptionsUIController.ActivateOptionsPanelForced()
    uint64_t off_adapter_act_options;   // IslandHUDOptionsScreenUnityAdapter.ActivateOptionsPanel() (map)
    uint64_t fn_instantiate_parent;   // Object.Instantiate(Object, Transform parent, bool worldSpace)
    uint64_t fn_set_name;   // Object.set_name(string)
    uint64_t fn_get_name;   // Object.get_name()
    uint64_t fn_get_transform;   // Component.get_transform()
    uint64_t fn_get_parent;   // Transform.get_parent()
    uint64_t fn_child_count;   // Transform.get_childCount()
    uint64_t fn_get_child;   // Transform.GetChild(int)
    uint64_t fn_get_gameobject;   // Component.get_gameObject()
    uint64_t fn_active_self;   // GameObject.get_activeSelf()
    uint64_t fn_local_pos;   // Transform.get_localPosition_Injected(out Vector3)
    uint64_t fn_local_scale;   // Transform.get_localScale_Injected(out Vector3)
    uint64_t fn_set_local_scale;   // Transform.set_localScale_Injected(ref Vector3)
    uint64_t fn_anchored_pos;   // RectTransform.get_anchoredPosition_Injected(out Vector2)
    uint64_t fn_set_anchored_pos;   // RectTransform.set_anchoredPosition_Injected(ref Vector2)
    uint64_t fn_size_delta;   // RectTransform.get_sizeDelta_Injected(out Vector2)
    uint64_t fn_set_size_delta;   // RectTransform.set_sizeDelta_Injected(ref Vector2)
    uint64_t fn_image_sprite;   // UnityEngine.UI.Image.get_sprite()
    uint64_t fn_set_image_sprite;   // UnityEngine.UI.Image.set_sprite(Sprite)
    uint64_t fn_in_children;   // Component.GetComponentInChildren(Type, bool includeInactive)
    uint64_t fn_type_from_handle;   // Type.GetTypeFromHandle(RuntimeTypeHandle)
    uint64_t fn_alloc_string;   // String.FastAllocateString(int)
    uint64_t fn_tmp_get_text;   // TMP_Text.get_text()
    uint64_t fn_lt_set_text;   // LocalizationTarget.SetNonTranslationText(string)
    uint64_t fn_nav_add_button;   // UINavPanel.AddButton(UIButton)
    uint64_t off_nav_activate_src;   // UINavPanel.Activate(UIInputSource)
    uint64_t off_nav_activate;   // UINavPanel.Activate()
    uint64_t fn_button_show;   // UIButton.AnimatedButtonShow()
    uint64_t fn_get_on_click;   // Button.get_onClick()
    uint64_t fn_set_on_click;   // Button.set_onClick(ButtonClickedEvent)
    uint64_t fn_button_reset;   // UIButton.ResetState(Action)
    uint64_t fn_get_component;   // Component.GetComponent(Type)
    uint64_t off_opt_audio_level;   // OptionsUIController.ChangeAudioLevel(float)
    uint64_t off_opt_audio_hold;   // OptionsUIController.ChangeAudioLevelHold(float)
    uint64_t off_opt_audio_music;   // OptionsUIController.SetAudioTypeMusic()
    uint64_t off_opt_audio_sfx;   // OptionsUIController.SetAudioTypeSFX()
    uint64_t off_opt_act_rumble;   // OptionsUIController.ActivateRumblePanel()
    uint64_t off_opt_act_audio;   // OptionsUIController.ActivateAudioPanel()
    uint64_t fn_find;   // Transform.Find(string path)
    uint64_t fn_set_active;   // GameObject.SetActive(bool)
    uint64_t fn_tmp_set_text;   // TMP_Text.set_text(string)
    uint64_t fn_nav_initialize;   // UINavPanel.Initialize()
    uint64_t fn_nav_current;   // UINavPanel.get_CurrentSelected()
    uint64_t off_opt_act_controls;   // OptionsUIController.ActivateControlsPanel()
    uint64_t off_opt_act_pairing;   // OptionsUIController.ActivatePairingPanel() (the Controls plank)
    uint64_t off_screen_size;   // Unity's screen manager: the size to draw at (this, int *w, int *h); 0: not looked up
    uint64_t off_set_resolution;   // the screen's (this, int w, int h, ...): sets the size to draw at
    uint64_t off_describe_surface;   // the screen manager's (this, format, int w, int h, ...): describes a surface
    uint64_t ret_window_surface;   // its return address for the window's images
    uint64_t ret_window_image[3];   // return addresses of nvnTextureBuilderSetSize2D for the window's images
    uint64_t script_globals_class;   // Il2CppClass *dk3ds.Globals, whose statics lead to the player's items
    uint64_t globals_state_manager;   // ... its static field that holds the state manager
    uint64_t manager_player_state;   // ... and that one's CPlayerState
    uint64_t player_respawn_update;   // PlayerRespawn.Update()
    uint64_t checkpoint_spawn_player;   // Checkpoint.ISC_SpawnPlayer()
    uint64_t bonus_room_message;   // BonusRoom.ISOH_ProcessMessage(message, sender, originator)
    uint64_t module_update;   // ScriptModule.Update()
    uint64_t module_list_objects;   // ScriptModule.add_all_objects_to_lists()
    uint64_t object_reinit;   // IScriptObject.ReInit()
    uint64_t object_set_frame;   // IScriptObject.ISO_SetFrame(ref Frame)
    uint64_t object_message;   // IScriptObject.ProcessMessage(message, sender, originator)
    uint64_t object_component_message;   // IScriptObject.DispatchComponentMessage(msg)
    uint32_t object_targets;   // IScriptObject.m_connection_target, then its first index and count
    uint32_t object_handler;   // IScriptObject.m_handler
    uint32_t object_frame;   // its place: three axes and a position
    uint32_t object_type;   // the script object's four-letter type
    uint64_t rise_multiplayer_think;   // CPlayerModuleRiseFromTheGrave.multiplayer_post_think()
    uint64_t creature_notify_touch;   // Creature.ISOH_NotifyTouch(toucher); this group is for 1.0.0's co-op repair, 0: not needed
    uint64_t creature_can_touch_player;   // Creature.CanTouchPlayer(toucher)
    uint64_t creature_resolve_contact;   // Creature.ResolveContact(obj, ref scrd, int msg)
    uint64_t creature_cr_resolve_contact;   // Creature.cr_ResolveContact(out dst, obj, ref scrd, int msg, out z)
    uint64_t creature_process_contact;   // Creature.ProcessContact(ref result, z)
    uint64_t creature_process_contact_ret;   // its return address in ResolveContact
    uint64_t creature_init_common;   // Creature.InitCommon()
    uint32_t creature_killed_by;   // Creature.mKilledByActor
    uint32_t creature_alive;   // Creature.mAlive (byte)
    uint32_t creature_remove_timer;   // Creature.mPostDeathCollisionRemoveTimer (float)
    uint32_t object_player;   // the script object's player interface, null for anything else
    uint64_t nx_input_update;   // FE.NXInput.Update()
    uint32_t nx_input_mode;   // FE.NXInput.mode: not 0 while it waits for controllers, then playersCount
    uint64_t fn_array_new;   // Array.CreateInstance(Type, int)
    uint64_t fn_array_copy;   // Array.Copy(Array, Array, int)
    uint64_t gc_barrier_on;
    uint64_t gc_cards;
    uint64_t off_nav_deactivate_panel;   // UINavPanel.DeactivatePanel()
    uint64_t off_nav_deactivate;   // UINavPanel.Deactivate()
    uint64_t off_panels_deactivate;   // UIPanelsController.DeactivatePanel(bool, int)
    uint64_t off_load_scene_tie_wipe;   // SceneLoader.LoadSceneTieWipe(ETransitionType)
    uint64_t off_map_launch_level;   // CMapManager.LaunchLevel(IScriptObject areaNodeId, ERestartMode)
    uint64_t off_start_level_summary;
    uint64_t off_cant_be_killed;   // UnityToolbox.CheatsData.get_PlayerCantBeKilled()
    uint64_t off_globals_class;   // metadata slot: Il2CppClass* of dk3ds.Globals (CGameStateSetDesiredWorldId)
    uint64_t off_main_class;   // metadata slot: Il2CppClass* of dk3ds.Main (LevelInfoFindByNameHash)
    uint32_t ind_on_pressed;   // IndependentButtonController.OnPressed
    uint32_t ind_on_press_anim;   // IndependentButtonController.OnStartPressAnimation
    uint32_t class_cctor_done;   // Il2CppClass.cctor_finished
    uint32_t globals_game_state;   // Globals.gpGameState (static)
    uint32_t globals_world;   // Globals.g (static)
    uint32_t game_state_desired;   // GameStateProfileData.mDesiredWorldId
    uint32_t game_state_current;   // GameStateProfileData.mCurrentWorldId
    uint32_t game_state_play_time;   // GameStateProfileData.mTotalPlayTime
    uint32_t main_common_data;   // Main.m_CommonData
    uint64_t model_awake;   // mrModelObject.CustomAwake(); this group is for the other second Kongs (dkcr_second_kong.h), 0: a version without Dixie
    uint64_t main_update;   // dk3ds.Main.Update()
    uint64_t pogo_can_jump;   // CPlayerModulePogoStick.CanPogoStickJump(player)
    uint64_t pogo_jump_held;   // CPlayerModulePogoStick.JumpHeldByPogoStickController(player)
    uint64_t flutter_can_jump;   // CPlayerModuleFlutterJump.CanFlutterJump(...)
    uint64_t mount_rider;   // CPlayerModuleMount.GetRiderInChain(ECharacterType)
    uint64_t chooser_show_second;   // ChooseCharacterMenuController.SetCurrentSecondaryCharacter()
    uint64_t chooser_start;   // ChooseCharacterMenuController.StartMultiplayer()
    uint64_t chooser_map_accept;   // ChooseCharacterMenuController.HandleWorldMapAccept()
    uint64_t widget_set_character;   // ChooseCharacterWidgetController.SetCharacter(int)
    uint64_t swapper_activate;   // WorldMapCharacterSwapper.TryActivate()
    uint64_t swapper_fix;   // WorldMapCharacterSwapper.TryFixChangeCharacter()
    uint64_t swapper_event;   // WorldMapCharacterSwapper.HandleExecuteIntEvent(int)
    uint64_t icon_set_second;   // CharacterTypeSetter.SetForSecondaryCharacter(ECharacterType)
    uint64_t health_set_second;   // SecondCharacterHealthPanelSetter.SetForSecondaryCharacter(ECharacterType)
    uint64_t fn_dont_destroy;   // Object.DontDestroyOnLoad(Object)
    uint64_t fn_set_hide_flags;   // Object.set_hideFlags(HideFlags)
    uint64_t fn_find_all;   // Resources.FindObjectsOfTypeAll(Type)
    uint64_t fn_sprite_rect;   // Sprite.get_rect_Injected(out Rect)
    uint64_t fn_sprite_padding;   // Sprite.GetPadding_Injected(out Vector4)
    uint64_t fn_gc_handle;   // GCHandle.GetTargetHandle(object, IntPtr, GCHandleType)
    uint64_t fn_get_layer;   // GameObject.get_layer()
    uint64_t fn_set_layer;   // GameObject.set_layer(int)
    uint64_t fn_active_in_hierarchy;   // GameObject.get_activeInHierarchy()
    uint64_t fn_renderer_enabled;   // Renderer.get_enabled()
    uint64_t fn_set_renderer_enabled;   // Renderer.set_enabled(bool)
    uint64_t fn_set_behaviour_enabled;   // Behaviour.set_enabled(bool)
    uint64_t fn_position;   // Transform.get_position_Injected(out Vector3)
    uint64_t fn_set_position;   // Transform.set_position_Injected(ref Vector3)
    uint64_t fn_rotation;   // Transform.get_rotation_Injected(out Quaternion)
    uint64_t fn_set_rotation;   // Transform.set_rotation_Injected(ref Quaternion)
    uint64_t fn_local_rotation;   // Transform.get_localRotation_Injected(out Quaternion)
    uint64_t fn_set_local_position;   // Transform.set_localPosition_Injected(ref Vector3)
    uint64_t fn_set_local_rotation;   // Transform.set_localRotation_Injected(ref Quaternion)
    uint64_t fn_type_by_name;   // Type.GetType(string)
    uint64_t fn_new_blank;   // RuntimeHelpers.GetUninitializedObject(Type)
    uint64_t fn_copy_object;   // Object.Instantiate(Object)
    uint64_t fn_shared_material;   // Renderer.get_sharedMaterial()
    uint64_t fn_set_main_texture;   // Material.set_mainTexture(Texture)
    uint64_t fn_set_texture;   // Material.SetTexture(string, Texture)
    uint64_t fn_texture_init;   // Texture2D..ctor(int, int, TextureFormat, bool mipChain)
    uint64_t fn_texture_pixels;   // Texture2D.GetWritableImageData(int)
    uint64_t fn_texture_apply;   // Texture2D.Apply(bool updateMipmaps, bool makeNoLongerReadable)
    uint64_t fn_mesh_vertices;   // Mesh.set_vertices(Vector3[])
    uint64_t fn_mesh_normals;   // Mesh.set_normals(Vector3[])
    uint64_t fn_mesh_uv;   // Mesh.set_uv(Vector2[])
    uint64_t fn_mesh_triangles;   // Mesh.set_triangles(int[])
    uint64_t fn_mesh_dynamic;   // Mesh.MarkDynamic()
    uint64_t fn_mesh_bounds;   // Mesh.RecalculateBounds()
    uint64_t fn_object_init;   // GameObject..ctor(string)
    uint64_t fn_add_component;   // GameObject.AddComponent(Type)
    uint64_t fn_set_parent;   // Transform.SetParent(Transform, bool worldPositionStays)
    uint64_t fn_filter_mesh;   // MeshFilter.set_sharedMesh(Mesh)
    uint64_t fn_set_material;   // Renderer.set_sharedMaterial(Material)
    uint64_t fn_mesh_init;   // Mesh..ctor()
    uint64_t fn_new_sprite;   // Sprite.Create(Texture2D, Rect, Vector2 pivot)
    uint64_t player_avoids;   // dk3ds.KONGPlayer.Player_CanAvoidDamage(EDamageType)
    uint64_t flutter_impulse;   // dk3ds.CPlayerModuleFlutterJump.ComputeFlutterJumpImpulse()
    int injected_native_self;   // the *_Injected icalls take the native pointer (UnityEngine.Object+0x10), not the managed object
} DkcrOff;

static const DkcrOff dkcr_off_100 = {
    .off_opt_initialize = 0x294ff90ull,
    .off_opt_act_options = 0x2950190ull,
    .off_opt_act_options_forced = 0x29501b0ull,
    .off_adapter_act_options = 0x298c490ull,
    .fn_instantiate_parent = 0x40e1690ull,
    .fn_set_name = 0x40e0980ull,
    .fn_get_name = 0x40e0840ull,
    .fn_get_transform = 0x40d23d0ull,
    .fn_get_parent = 0x40ea780ull,
    .fn_child_count = 0x40ed590ull,
    .fn_get_child = 0x40edb20ull,
    .fn_get_gameobject = 0x40d2440ull,
    .fn_active_self = 0x40d8640ull,
    .fn_local_pos = 0x40eabe0ull,
    .fn_local_scale = 0x40ebad0ull,
    .fn_set_local_scale = 0x40ebbc0ull,
    .script_globals_class = 0x53878e8ull,
    .globals_state_manager = 0xa48,
    .manager_player_state = 0x78,
    .player_respawn_update = 0x27c6db0ull,
    .checkpoint_spawn_player = 0x26f0570ull,
    .bonus_room_message = 0x2846b90ull,
    .module_update = 0x27eee00ull,
    .module_list_objects = 0x27ead00ull,
    .object_reinit = 0x27586e0ull,
    .object_set_frame = 0x274c730ull,
    .object_message = 0x274cdd0ull,
    .object_component_message = 0x2758480ull,
    .object_targets = 0x68,
    .object_handler = 0xe0,
    .object_frame = 0x78,
    .object_type = 0x13c,
    .rise_multiplayer_think = 0x25b2530ull,
    .fn_anchored_pos = 0x40e9740ull,
    .fn_set_anchored_pos = 0x40e9830ull,
    .fn_size_delta = 0x40e9920ull,
    .fn_set_size_delta = 0x40e9a10ull,
    .fn_image_sprite = 0x41f48b0ull,
    .fn_set_image_sprite = 0x41e1820ull,
    .fn_in_children = 0x40d2a80ull,
    .fn_type_from_handle = 0x3d1bf80ull,
    .fn_alloc_string = 0x3b79090ull,
    .fn_tmp_get_text = 0x40109b0ull,
    .fn_lt_set_text = 0x27b7750ull,
    .fn_nav_add_button = 0x1ded410ull,
    .off_nav_activate_src = 0x1defb80ull,
    .off_nav_activate = 0x1defcb0ull,
    .fn_button_show = 0x1dec4d0ull,
    .fn_get_on_click = 0x41db8b0ull,
    .fn_set_on_click = 0x41db8c0ull,
    .fn_button_reset = 0x1debb50ull,
    .fn_get_component = 0x40d24b0ull,
    .off_opt_audio_level = 0x2950bd0ull,
    .off_opt_audio_hold = 0x2950a80ull,
    .off_opt_audio_music = 0x2951240ull,
    .off_opt_audio_sfx = 0x2951250ull,
    .off_opt_act_rumble = 0x2950500ull,
    .off_opt_act_audio = 0x29501d0ull,
    .fn_find = 0x40ed750ull,
    .fn_set_active = 0x40d85c0ull,
    .fn_tmp_set_text = 0x4010b40ull,
    .fn_nav_initialize = 0x1ded720ull,
    .fn_nav_current = 0x1ded6f0ull,
    .off_opt_act_controls = 0x29504e0ull,
    .off_opt_act_pairing = 0x2950720ull,
    .creature_notify_touch = 0x203a8a0ull,
    .creature_can_touch_player = 0x2001d50ull,
    .creature_resolve_contact = 0x2006490ull,
    .creature_cr_resolve_contact = 0x20059d0ull,
    .creature_process_contact = 0x20067a0ull,
    .creature_process_contact_ret = 0x2006780ull,
    .creature_init_common = 0x2017b30ull,
    .creature_killed_by = 0xf0,
    .creature_alive = 0x11d,
    .creature_remove_timer = 0x230,
    .object_player = 0x1e0,
    .nx_input_update = 0x1d648c0ull,
    .nx_input_mode = 0x60,
    .fn_array_new = 0x3d33560ull,
    .fn_array_copy = 0x3d335f0ull,
    .gc_barrier_on = 0x570e4f0ull,
    .gc_cards = 0x55424e0ull,
    .off_nav_deactivate_panel = 0x1df2900ull,
    .off_nav_deactivate = 0x1df1400ull,
    .off_panels_deactivate = 0x1df7720ull,
    .off_load_scene_tie_wipe = 0x1f7fcc0ull,
    .off_map_launch_level = 0x26fd260ull,
    .off_start_level_summary = 0x1d4c220ull,
    .off_cant_be_killed = 0x1d887e0ull,
    .off_globals_class = 0x53878e8ull,
    .off_main_class = 0x5388c38ull,
    .ind_on_pressed = 0x68,
    .ind_on_press_anim = 0x70,
    .class_cctor_done = 0xe0,
    .globals_game_state = 0xa48,
    .globals_world = 0xfe8,
    .game_state_desired = 0x60,
    .game_state_current = 0x64,
    .game_state_play_time = 0x4c,
    .main_common_data = 0x50,
    .injected_native_self = 0,
};

static const DkcrOff dkcr_off_110 = {
    .off_opt_initialize = 0x2e1ca30ull,
    .off_opt_act_options = 0x2e1cc30ull,
    .off_opt_act_options_forced = 0x2e1cc50ull,
    .off_adapter_act_options = 0x2e4d420ull,
    .fn_instantiate_parent = 0x50465c0ull,
    .fn_set_name = 0x5045550ull,
    .fn_get_name = 0x5045360ull,
    .fn_get_transform = 0x5034570ull,
    .fn_get_parent = 0x50537e0ull,
    .fn_child_count = 0x50570d0ull,
    .fn_get_child = 0x5057d40ull,
    .fn_get_gameobject = 0x5034770ull,
    .fn_active_self = 0x503c840ull,
    .fn_local_pos = 0x5053db0ull,
    .fn_local_scale = 0x5054f20ull,
    .fn_set_local_scale = 0x5055050ull,
    .script_globals_class = 0x695b2c0ull,
    .globals_state_manager = 0xa68,
    .manager_player_state = 0x80,
    .player_respawn_update = 0x2c55630ull,
    .checkpoint_spawn_player = 0x2b75300ull,
    .bonus_room_message = 0x2cda310ull,
    .module_update = 0x2c7ee20ull,
    .module_list_objects = 0x2c7a8d0ull,
    .object_reinit = 0x2be03d0ull,
    .object_set_frame = 0x2bd1380ull,
    .object_message = 0x2bd4fd0ull,
    .object_component_message = 0x2be0160ull,
    .object_targets = 0x58,
    .object_handler = 0xd0,
    .object_frame = 0x68,
    .object_type = 0x12c,
    .rise_multiplayer_think = 0x2a39fe0ull,
    .fn_anchored_pos = 0x5052370ull,
    .fn_set_anchored_pos = 0x5052490ull,
    .fn_size_delta = 0x50525c0ull,
    .fn_set_size_delta = 0x50526e0ull,
    .fn_image_sprite = 0x51ee440ull,
    .fn_set_image_sprite = 0x51dba90ull,
    .fn_in_children = 0x50353e0ull,
    .fn_type_from_handle = 0x4b9b440ull,
    .fn_alloc_string = 0x49ef080ull,
    .fn_tmp_get_text = 0x4f47d80ull,
    .fn_lt_set_text = 0x2d9afa0ull,
    .fn_nav_add_button = 0x2256b90ull,
    .off_nav_activate_src = 0x22592b0ull,
    .off_nav_activate = 0x22593e0ull,
    .fn_button_show = 0x22559f0ull,
    .fn_get_on_click = 0x51d5d30ull,
    .fn_set_on_click = 0x51d5d40ull,
    .fn_button_reset = 0x2254fe0ull,
    .fn_get_component = 0x5034970ull,
    .off_opt_audio_level = 0x2e1d670ull,
    .off_opt_audio_hold = 0x2e1d520ull,
    .off_opt_audio_music = 0x2e1dce0ull,
    .off_opt_audio_sfx = 0x2e1dcf0ull,
    .off_opt_act_rumble = 0x2e1cfa0ull,
    .off_opt_act_audio = 0x2e1cc70ull,
    .fn_find = 0x5057790ull,
    .fn_set_active = 0x503c700ull,
    .fn_tmp_set_text = 0x4f47f10ull,
    .fn_nav_initialize = 0x2256e80ull,
    .fn_nav_current = 0x2256e50ull,
    .off_opt_act_controls = 0x2e1cf80ull,
    .off_opt_act_pairing = 0x2e1d1c0ull,
    .nx_input_update = 0x21cba20ull,
    .nx_input_mode = 0x68,
    .fn_array_new = 0x4bb1d00ull,
    .fn_array_copy = 0x4bb1d90ull,
    .gc_barrier_on = 0x6d19d60ull,
    .gc_cards = 0x6b4dd50ull,
    .off_nav_deactivate_panel = 0x225caf0ull,
    .off_nav_deactivate = 0x225b380ull,
    .off_screen_size = 0x1184fa4ull,
    .off_set_resolution = 0x11c88acull,
    .off_describe_surface = 0xf6d644ull,
    .ret_window_surface = 0x119d674ull,
    .ret_window_image = {0x11c2b8cull, 0x11c2c24ull, 0x11c2dc4ull},
    .off_panels_deactivate = 0x22623a0ull,
    .off_load_scene_tie_wipe = 0x2385240ull,
    .off_map_launch_level = 0x2b81f10ull,
    .off_start_level_summary = 0x21b16b0ull,
    .off_cant_be_killed = 0x21f1360ull,
    .off_globals_class = 0x695b2c0ull,
    .off_main_class = 0x695c7e8ull,
    .ind_on_pressed = 0x60,
    .ind_on_press_anim = 0x68,
    .class_cctor_done = 0xe4,
    .globals_game_state = 0xa68,
    .globals_world = 0x1028,
    .game_state_desired = 0x64,
    .game_state_current = 0x68,
    .game_state_play_time = 0x50,
    .main_common_data = 0x60,
    .model_awake = 0x2cbdea0ull,
    .main_update = 0x2965c00ull,
    .pogo_can_jump = 0x2a38c00ull,
    .pogo_jump_held = 0x2a38e30ull,
    .flutter_can_jump = 0x29fdcb0ull,
    .mount_rider = 0x2a24f10ull,
    .chooser_show_second = 0x25f0c40ull,
    .chooser_start = 0x25f53e0ull,
    .chooser_map_accept = 0x25f5b40ull,
    .widget_set_character = 0x25f6790ull,
    .swapper_activate = 0x2e29310ull,
    .swapper_fix = 0x2e297d0ull,
    .swapper_event = 0x2e29b90ull,
    .icon_set_second = 0x2db4410ull,
    .health_set_second = 0x2c1dce0ull,
    .fn_dont_destroy = 0x50471c0ull,
    .fn_set_hide_flags = 0x50474b0ull,
    .fn_find_all = 0x502e2f0ull,
    .fn_sprite_rect = 0x4fc7e40ull,
    .fn_sprite_padding = 0x4fc78f0ull,
    .fn_gc_handle = 0x4a96f00ull,
    .fn_get_layer = 0x503c4a0ull,
    .fn_set_layer = 0x503c5c0ull,
    .fn_active_in_hierarchy = 0x503c960ull,
    .fn_renderer_enabled = 0x4fee910ull,
    .fn_set_renderer_enabled = 0x4feea30ull,
    .fn_set_behaviour_enabled = 0x5033480ull,
    .fn_position = 0x5053b40ull,
    .fn_set_position = 0x5053c70ull,
    .fn_rotation = 0x5054c60ull,
    .fn_set_rotation = 0x5054ce0ull,
    .fn_local_rotation = 0x5054d60ull,
    .fn_set_local_position = 0x5053ee0ull,
    .fn_set_local_rotation = 0x5054de0ull,
    .fn_type_by_name = 0x4ba2940ull,
    .fn_new_blank = 0x4a9d0b0ull,
    .fn_copy_object = 0x5046200ull,
    .fn_shared_material = 0x4ff0920ull,
    .fn_set_main_texture = 0x4ff6f40ull,
    .fn_set_texture = 0x4ffb810ull,
    .fn_texture_init = 0x500c4a0ull,
    .fn_texture_pixels = 0x500bc30ull,
    .fn_texture_apply = 0x500c8f0ull,
    .fn_mesh_vertices = 0x5002620ull,
    .fn_mesh_normals = 0x5002710ull,
    .fn_mesh_uv = 0x50028f0ull,
    .fn_mesh_triangles = 0x5005060ull,
    .fn_mesh_dynamic = 0x5007930ull,
    .fn_mesh_bounds = 0x5007300ull,
    .fn_object_init = 0x503cf80ull,
    .fn_add_component = 0x503c110ull,
    .fn_set_parent = 0x5055750ull,
    .fn_filter_mesh = 0x4fff190ull,
    .fn_set_material = 0x4ff0ab0ull,
    .fn_mesh_init = 0x4fff910ull,
    .fn_new_sprite = 0x4fc93c0ull,
    .player_avoids = 0x28ca4a0ull,
    .flutter_impulse = 0x29fe610ull,
    .injected_native_self = 1,
};

// The offsets of the running build, NULL for a version we have none for (the hooks are not installed then).
static inline const DkcrOff *dkcr_off_or_null(void) {
    return rt_game_version == 100 ? &dkcr_off_100 : rt_game_version == 110 ? &dkcr_off_110 : (const DkcrOff *)0;
}
static inline const DkcrOff *dkcr_off(void) {
    return dkcr_off_or_null();   // callers run after the version check in dkcr_options_init / dkcr_tools_init
}
