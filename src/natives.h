// Made by tools/natives.py. Do not edit.
#pragma once
#include "hook.h"
namespace id {
constexpr unsigned long long ACTIVATE_PHYSICS = 0x710311ADF0E20730;
constexpr unsigned long long ADD_AMMO_TO_PED = 0x78F0424C34306220;
constexpr unsigned long long ADD_BLIP_FOR_COORD = 0x5A039BB0BCA604B6;
constexpr unsigned long long ADD_BLIP_FOR_ENTITY = 0x5CDE92C702A8FCE7;
constexpr unsigned long long ADD_BLIP_FOR_RADIUS = 0x46818D79B1F7499A;
constexpr unsigned long long ADD_EXPLOSION = 0xE3AD2BDBAEE269AC;
constexpr unsigned long long ADD_RELATIONSHIP_GROUP = 0xF372BC22FCB88606;
constexpr unsigned long long ADD_SHOCKING_EVENT_AT_POSITION = 0xD9F8455409B525E9;
constexpr unsigned long long ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME = 0x6C188BE134E074AA;
constexpr unsigned long long ADD_TEXT_COMPONENT_SUBSTRING_TEXT_LABEL_HASH_KEY = 0x17299B63C7683A2B;
constexpr unsigned long long ADD_TO_CLOCK_TIME = 0xD716F30D8C8980E2;
constexpr unsigned long long ANIMPOSTFX_PLAY = 0x2206BF9A37B7F724;
constexpr unsigned long long ANIMPOSTFX_STOP = 0x068E835A1D0DC0E3;
constexpr unsigned long long APPLY_DAMAGE_TO_PED = 0x697157CED63F18D4;
constexpr unsigned long long APPLY_FORCE_TO_ENTITY = 0xC5F68BE9613E2D18;
constexpr unsigned long long APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS = 0x18FF00FC7EFF559E;
constexpr unsigned long long APPLY_PED_DAMAGE_DECAL = 0x397C38AA7B4A5F83;
constexpr unsigned long long APPLY_PED_DAMAGE_PACK = 0x46DF918788CB093F;
constexpr unsigned long long ATTACH_ENTITY_TO_ENTITY = 0x6B9BBD38AB0796DF;
constexpr unsigned long long BEGIN_TEXT_COMMAND_DISPLAY_TEXT = 0x25FBB336DF1804CB;
constexpr unsigned long long BEGIN_TEXT_COMMAND_SET_BLIP_NAME = 0xF9113A30DE5C6670;
constexpr unsigned long long BEGIN_TEXT_COMMAND_THEFEED_POST = 0x202709F4C58A0424;
constexpr unsigned long long CLEAR_AREA = 0xA56F01F3765B93A0;
constexpr unsigned long long CLEAR_ENTITY_LAST_DAMAGE_ENTITY = 0xA72CD9CA74A5ECBA;
constexpr unsigned long long CLEAR_FOCUS = 0x31B73D1EA9F01DA2;
constexpr unsigned long long CLEAR_NITROUS = 0xC889AE921400E1ED;
constexpr unsigned long long CLEAR_OVERRIDE_WEATHER = 0x338D2E3477711050;
constexpr unsigned long long CLEAR_PED_BLOOD_DAMAGE = 0x8FE22675A5A45817;
constexpr unsigned long long CLEAR_PED_DAMAGE_DECAL_BY_ZONE = 0x523C79AEEFCC4A2A;
constexpr unsigned long long CLEAR_PED_ENV_DIRT = 0x6585D955A68452A5;
constexpr unsigned long long CLEAR_PED_PROP = 0x0943E5B8E078E76E;
constexpr unsigned long long CLEAR_PED_TASKS = 0xE1EF3C1216AFF2CD;
constexpr unsigned long long CLEAR_PED_TASKS_IMMEDIATELY = 0xAAA34F8A7CB32098;
constexpr unsigned long long CLEAR_PLAYER_WANTED_LEVEL = 0xB302540597885499;
constexpr unsigned long long CLEAR_TIMECYCLE_MODIFIER = 0x0F07E7745A236711;
constexpr unsigned long long CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR = 0x55E1D2758F34E437;
constexpr unsigned long long CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR = 0x5FFBDEEC3E8E2009;
constexpr unsigned long long CLEAR_WEATHER_TYPE_PERSIST = 0xCCC39339BEF76CF5;
constexpr unsigned long long CLONE_PED_TO_TARGET = 0xE952D6431689AD9A;
constexpr unsigned long long CONTROL_LANDING_GEAR = 0xCFC8BE9A5E1FE575;
constexpr unsigned long long CREATE_CAM = 0xC3981DCE61D9E13F;
constexpr unsigned long long CREATE_MODEL_HIDE = 0x8A97BCA30A0CE478;
constexpr unsigned long long CREATE_OBJECT = 0x509D5878EB39E842;
constexpr unsigned long long CREATE_PED = 0xD49F9B0955C367DE;
constexpr unsigned long long CREATE_RANDOM_PED = 0xB4AC7D0CF06BFE8F;
constexpr unsigned long long CREATE_VEHICLE = 0xAF35D0D2583051B0;
constexpr unsigned long long DECOR_EXIST_ON = 0x05661B80A8C9165F;
constexpr unsigned long long DELETE_ENTITY = 0xAE3CBE5BF394C9C9;
constexpr unsigned long long DESTROY_CAM = 0x865908C81A2C22E9;
constexpr unsigned long long DETACH_ENTITY = 0x961AC54BF0613F5D;
constexpr unsigned long long DISABLE_ALL_CONTROL_ACTIONS = 0x5F4B6931816E599B;
constexpr unsigned long long DISABLE_CONTROL_ACTION = 0xFE99B66D079CF6BC;
constexpr unsigned long long DOES_BLIP_EXIST = 0xA6DB27D19ECBB7DA;
constexpr unsigned long long DOES_ENTITY_EXIST = 0x7239B21A38F536BA;
constexpr unsigned long long DOES_SCENARIO_EXIST_IN_AREA = 0x5A59271FFADD33C1;
constexpr unsigned long long DO_SCREEN_FADE_IN = 0xD4E8E24955024033;
constexpr unsigned long long DO_SCREEN_FADE_OUT = 0x891B5B39AC6302AF;
constexpr unsigned long long DRAW_LIGHT_WITH_RANGE = 0xF2A1B2771A01DBD4;
constexpr unsigned long long DRAW_MARKER = 0x28477EC23D892089;
constexpr unsigned long long DRAW_RECT = 0x3A618A217E5154F0;
constexpr unsigned long long DRAW_SPRITE = 0xE7FFAE5EBF23D890;
constexpr unsigned long long END_TEXT_COMMAND_DISPLAY_TEXT = 0xCD015E5BB0D96A57;
constexpr unsigned long long END_TEXT_COMMAND_SET_BLIP_NAME = 0xBC38B49BCB83BC9B;
constexpr unsigned long long END_TEXT_COMMAND_THEFEED_POST_TICKER = 0x2ED7843F8F801023;
constexpr unsigned long long EXPLODE_VEHICLE = 0xBA71116ADF5B514C;
constexpr unsigned long long FORCE_GROUND_SNOW_PASS = 0x6E9EF3A33C8899F8;
constexpr unsigned long long FREEZE_ENTITY_POSITION = 0x428CA6DBD1094446;
constexpr unsigned long long FULLY_CHARGE_NITROUS = 0x1A2BCC8C636F9226;
constexpr unsigned long long GET_AMMO_IN_CLIP = 0x2E1202248937775C;
constexpr unsigned long long GET_AMMO_IN_PED_WEAPON = 0x015A522136D7F951;
constexpr unsigned long long GET_ASPECT_RATIO = 0xF1307EF624A80D87;
constexpr unsigned long long GET_BLIP_FROM_ENTITY = 0xBC8DBDCA2436F7E8;
constexpr unsigned long long GET_BLIP_INFO_ID_COORD = 0xFA7C7F0AADF25D09;
constexpr unsigned long long GET_CLOCK_DAY_OF_MONTH = 0x3D10BC92A4DB1D35;
constexpr unsigned long long GET_CLOCK_DAY_OF_WEEK = 0xD972E4BD7AEB235F;
constexpr unsigned long long GET_CLOCK_HOURS = 0x25223CA6B4D20B7F;
constexpr unsigned long long GET_CLOCK_MINUTES = 0x13D2B8ADD79640F2;
constexpr unsigned long long GET_CLOCK_MONTH = 0xBBC72712E80257A1;
constexpr unsigned long long GET_CLOCK_YEAR = 0x961777E64BDAF717;
constexpr unsigned long long GET_CLOSEST_FIRE_POS = 0x352A9F6BCF90081F;
constexpr unsigned long long GET_CLOSEST_OBJECT_OF_TYPE = 0xE143FA2249364369;
constexpr unsigned long long GET_CLOSEST_VEHICLE_NODE_WITH_HEADING = 0xFF071FB798B803B0;
constexpr unsigned long long GET_CONTROL_NORMAL = 0xEC3C9B8D5327B563;
constexpr unsigned long long GET_CONVERTIBLE_ROOF_STATE = 0xF8C397922FC03F41;
constexpr unsigned long long GET_DISABLED_CONTROL_NORMAL = 0x11E65974A982637C;
constexpr unsigned long long GET_DISPLAY_NAME_FROM_VEHICLE_MODEL = 0xB215AAC32D25D019;
constexpr unsigned long long GET_DLC_VEHICLE_MODEL = 0xECC01B7C5763333C;
constexpr unsigned long long GET_ENTITY_BONE_INDEX_BY_NAME = 0xFB71170B7E76ACBA;
constexpr unsigned long long GET_ENTITY_COORDS = 0x3FEF770D40960D5A;
constexpr unsigned long long GET_ENTITY_FORWARD_VECTOR = 0x0A794A5A57F8DF91;
constexpr unsigned long long GET_ENTITY_HEADING = 0xE83D4F9BA2A38914;
constexpr unsigned long long GET_ENTITY_HEALTH = 0xEEF059FAD016D209;
constexpr unsigned long long GET_ENTITY_MAX_HEALTH = 0x15D757606D170C3C;
constexpr unsigned long long GET_ENTITY_MODEL = 0x9F47B058362C84B5;
constexpr unsigned long long GET_ENTITY_PITCH = 0xD45DC2893621E1FE;
constexpr unsigned long long GET_ENTITY_PLAYER_IS_FREE_AIMING_AT = 0x2975C866E6713290;
constexpr unsigned long long GET_ENTITY_ROLL = 0x831E0242595560DF;
constexpr unsigned long long GET_ENTITY_ROTATION = 0xAFBD61CC738D9EB9;
constexpr unsigned long long GET_ENTITY_ROTATION_VELOCITY = 0x213B91045D09B983;
constexpr unsigned long long GET_ENTITY_SPEED = 0xD5037BA82E12416F;
constexpr unsigned long long GET_ENTITY_SPEED_VECTOR = 0x9A8D700A51CB7B0D;
constexpr unsigned long long GET_ENTITY_SUBMERGED_LEVEL = 0xE81AFC1BC4CC41CE;
constexpr unsigned long long GET_ENTITY_VELOCITY = 0x4805D2B1D8CF94A9;
constexpr unsigned long long GET_FILENAME_FOR_AUDIO_CONVERSATION = 0x7B5280EBA9840C72;
constexpr unsigned long long GET_FINAL_RENDERED_CAM_COORD = 0xA200EB1EE790F448;
constexpr unsigned long long GET_FINAL_RENDERED_CAM_FOV = 0x80EC114669DAEFF4;
constexpr unsigned long long GET_FIRST_BLIP_INFO_ID = 0x1BEDE233E6CD2A1F;
constexpr unsigned long long GET_FOLLOW_PED_CAM_VIEW_MODE = 0x8D4D46230B2C353A;
constexpr unsigned long long GET_FRAME_TIME = 0x15C40837039FFAF7;
constexpr unsigned long long GET_GAMEPLAY_CAM_COORD = 0x14D6F5678D8F1B37;
constexpr unsigned long long GET_GAMEPLAY_CAM_ROT = 0x837765A25378F0BB;
constexpr unsigned long long GET_GROUND_Z_FOR_3D_COORD = 0xC906A7DAB05C8D2B;
constexpr unsigned long long GET_INTERIOR_FROM_ENTITY = 0x2107BA504071A6BB;
constexpr unsigned long long GET_IS_VEHICLE_ENGINE_RUNNING = 0xAE31E7DF9B5B132E;
constexpr unsigned long long GET_LAST_PED_IN_VEHICLE_SEAT = 0x83F969AA1EE2A664;
constexpr unsigned long long GET_MAKE_NAME_FROM_VEHICLE_MODEL = 0xF7AF4F159FF99F97;
constexpr unsigned long long GET_MAX_WANTED_LEVEL = 0x462E0DB9B137DC5F;
constexpr unsigned long long GET_MISSION_FLAG = 0xA33CDCCDA663159E;
constexpr unsigned long long GET_MODEL_DIMENSIONS = 0x03E8D3D5F549087A;
constexpr unsigned long long GET_NAME_OF_ZONE = 0xCD90657D4C30E1CA;
constexpr unsigned long long GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING = 0x80CA6A8B6C094CC4;
constexpr unsigned long long GET_NUMBER_OF_FIRES_IN_RANGE = 0x50CAD495A460B305;
constexpr unsigned long long GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS = 0x27561561732A7842;
constexpr unsigned long long GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS = 0x5FAF9754E789FB47;
constexpr unsigned long long GET_NUMBER_OF_PED_TEXTURE_VARIATIONS = 0x8F7156A3142A6BAD;
constexpr unsigned long long GET_NUM_DLC_VEHICLES = 0xA7A866D21CD2329B;
constexpr unsigned long long GET_NUM_VEHICLE_MODS = 0xE38E9162A2500646;
constexpr unsigned long long GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS = 0x2274BC1C4885E333;
constexpr unsigned long long GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS = 0x1899F328B0E12848;
constexpr unsigned long long GET_PED_ARMOUR = 0x9483AF821605B1D8;
constexpr unsigned long long GET_PED_BONE_COORDS = 0x17C07FC640E86B4E;
constexpr unsigned long long GET_PED_BONE_INDEX = 0x3F428D08BE5AAE31;
constexpr unsigned long long GET_PED_DRAWABLE_VARIATION = 0x67F3780DD425D4FC;
constexpr unsigned long long GET_PED_GROUP_INDEX = 0xF162E133B4E7A675;
constexpr unsigned long long GET_PED_IN_VEHICLE_SEAT = 0xBB40DD2270B65366;
constexpr unsigned long long GET_PED_LAST_WEAPON_IMPACT_COORD = 0x6C4D0409BA1A2BC2;
constexpr unsigned long long GET_PED_NEARBY_PEDS = 0x23F8F5FC7E8C4A6B;
constexpr unsigned long long GET_PED_NEARBY_VEHICLES = 0xCFF869CBFA210D82;
constexpr unsigned long long GET_PED_PALETTE_VARIATION = 0xE3DD5F2A84B42281;
constexpr unsigned long long GET_PED_PROP_INDEX = 0x898CC20EA75BACD8;
constexpr unsigned long long GET_PED_PROP_TEXTURE_INDEX = 0xE131A28626F81AB2;
constexpr unsigned long long GET_PED_RELATIONSHIP_GROUP_HASH = 0x7DBDD04862D95F04;
constexpr unsigned long long GET_PED_SOURCE_OF_DEATH = 0x93C8B64DEB84728C;
constexpr unsigned long long GET_PED_STEALTH_MOVEMENT = 0x7C2AC9CA66575FBF;
constexpr unsigned long long GET_PED_TEXTURE_VARIATION = 0x04A355E041E004E6;
constexpr unsigned long long GET_PED_TYPE = 0xFF059E1E4C01E63C;
constexpr unsigned long long GET_PLAYERS_LAST_VEHICLE = 0xB6997A7EB3F5C8C0;
constexpr unsigned long long GET_PLAYER_GROUP = 0x0D127585F77030AF;
constexpr unsigned long long GET_PLAYER_SPRINT_TIME_REMAINING = 0x1885BC9B108B4C99;
constexpr unsigned long long GET_PLAYER_WANTED_LEVEL = 0xE28E54788CE8F12D;
constexpr unsigned long long GET_PREV_WEATHER_TYPE_HASH_NAME = 0x564B884A05EC45A3;
constexpr unsigned long long GET_RAIN_LEVEL = 0x96695E368AD855F3;
constexpr unsigned long long GET_RANDOM_INT_IN_RANGE = 0xD53343AA4FB7DD28;
constexpr unsigned long long GET_SAFE_COORD_FOR_PED = 0xB61C8E878A4199CA;
constexpr unsigned long long GET_SCREEN_COORD_FROM_WORLD_COORD = 0x34E82F05DF2974F5;
constexpr unsigned long long GET_SELECTED_PED_WEAPON = 0x0A6DB4965674D243;
constexpr unsigned long long GET_SHAPE_TEST_RESULT = 0x3D87450E15D98694;
constexpr unsigned long long GET_STREET_NAME_AT_COORD = 0x2EB41072B4C1E4C0;
constexpr unsigned long long GET_TIMECYCLE_MODIFIER_INDEX = 0xFDF3D97C674AFB66;
constexpr unsigned long long GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC = 0xDB89591E290D9182;
constexpr unsigned long long GET_VEHICLE_BODY_HEALTH = 0xF271147EB7B40F12;
constexpr unsigned long long GET_VEHICLE_CLASS_FROM_NAME = 0xDEDF1C8BD47C2200;
constexpr unsigned long long GET_VEHICLE_COLOURS = 0xA19435F193E081AC;
constexpr unsigned long long GET_VEHICLE_CURRENT_DRIVE_GEAR = 0x56185A25D45A0DCD;
constexpr unsigned long long GET_VEHICLE_DIRT_LEVEL = 0x8F17BC8BA08DA62B;
constexpr unsigned long long GET_VEHICLE_DOOR_ANGLE_RATIO = 0xFE3F9C29F7B32BD5;
constexpr unsigned long long GET_VEHICLE_ENGINE_HEALTH = 0xC45D23BAF168AAB8;
constexpr unsigned long long GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS = 0xA7C4F2C6E744A550;
constexpr unsigned long long GET_VEHICLE_MOD = 0x772960298DA26FDB;
constexpr unsigned long long GET_VEHICLE_PED_IS_IN = 0x9A9112A0FE9A4713;
constexpr unsigned long long GET_VEHICLE_TYRE_SMOKE_COLOR = 0xB635392A4938B3C3;
constexpr unsigned long long GET_VEHICLE_WINDOW_TINT = 0x0EE21293DAD47C95;
constexpr unsigned long long GET_WATER_HEIGHT = 0xF6829842C06AE524;
constexpr unsigned long long GET_WAYPOINT_BLIP_ENUM_ID = 0x186E5D252FA50E7D;
constexpr unsigned long long GET_WEAPONTYPE_MODEL = 0xF46CDC33180FDA94;
constexpr unsigned long long GET_WEAPON_COMPONENT_TYPE_MODEL = 0x0DB57B41EC1DB083;
constexpr unsigned long long GIVE_PED_HELMET = 0x54C7C4A94367717E;
constexpr unsigned long long GIVE_WEAPON_COMPONENT_TO_PED = 0xD966D51AA5B28BB9;
constexpr unsigned long long GIVE_WEAPON_TO_PED = 0xBF0FD6E56C964FCB;
constexpr unsigned long long HAS_ANIM_DICT_LOADED = 0xD031A9162D01088C;
constexpr unsigned long long HAS_ANIM_SET_LOADED = 0xC4EA073D86FB29B0;
constexpr unsigned long long HAS_CLIP_SET_LOADED = 0x318234F4F3738AF3;
constexpr unsigned long long HAS_COLLISION_LOADED_AROUND_ENTITY = 0xE9676F61BC0B3321;
constexpr unsigned long long HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY = 0xC86D67D52A707CF8;
constexpr unsigned long long HAS_ENTITY_CLEAR_LOS_TO_ENTITY = 0xFCDFF7B72D23A1AC;
constexpr unsigned long long HAS_ENTITY_COLLIDED_WITH_ANYTHING = 0x8BAD02F0368D9E14;
constexpr unsigned long long HAS_MODEL_LOADED = 0x98A4EB5D89A0C952;
constexpr unsigned long long HAS_PED_GOT_WEAPON = 0x8DECB02F88F428BC;
constexpr unsigned long long HAS_STREAMED_TEXTURE_DICT_LOADED = 0x0145F696AAAAD2E4;
constexpr unsigned long long HAS_WEAPON_ASSET_LOADED = 0x36E353271F0E90EE;
constexpr unsigned long long HIDE_HUD_AND_RADAR_THIS_FRAME = 0x719FF505F097FD20;
constexpr unsigned long long HIDE_HUD_COMPONENT_THIS_FRAME = 0x6806C51AD12B83B8;
constexpr unsigned long long IS_ANY_SPEECH_PLAYING = 0x729072355FA39EC9;
constexpr unsigned long long IS_CONTROL_PRESSED = 0xF3A21BCD95725A4A;
constexpr unsigned long long IS_CUTSCENE_PLAYING = 0xD3C2E180A40F031E;
constexpr unsigned long long IS_DISABLED_CONTROL_PRESSED = 0xE2587F8CBBD87B1D;
constexpr unsigned long long IS_ENTITY_A_MISSION_ENTITY = 0x0A7B270912999B3C;
constexpr unsigned long long IS_ENTITY_A_PED = 0x524AC5ECEA15343E;
constexpr unsigned long long IS_ENTITY_DEAD = 0x5F9532F3B5CC2551;
constexpr unsigned long long IS_ENTITY_IN_AIR = 0x886E37EC497200B6;
constexpr unsigned long long IS_ENTITY_IN_WATER = 0xCFB0A0D8EDD145A3;
constexpr unsigned long long IS_ENTITY_ON_SCREEN = 0xE659E47AF827484B;
constexpr unsigned long long IS_ENTITY_PLAYING_ANIM = 0x1F0B79228E461EC9;
constexpr unsigned long long IS_ENTITY_TOUCHING_ENTITY = 0x17FFC1B2BA35A494;
constexpr unsigned long long IS_EXPLOSION_IN_SPHERE = 0xAB0F816885B0E483;
constexpr unsigned long long IS_GAMEPLAY_HINT_ACTIVE = 0xE520FF1AD2785B40;
constexpr unsigned long long IS_HELP_MESSAGE_BEING_DISPLAYED = 0x4D79439A6B55AC67;
constexpr unsigned long long IS_MINIGAME_IN_PROGRESS = 0x2B4A15E44DE0F478;
constexpr unsigned long long IS_MODEL_A_VEHICLE = 0x19AAC8F07BFEC53E;
constexpr unsigned long long IS_MODEL_IN_CDIMAGE = 0x35B9E0803292B641;
constexpr unsigned long long IS_MODEL_VALID = 0xC0296A2EDF545E92;
constexpr unsigned long long IS_PAUSE_MENU_ACTIVE = 0xB0034A223497FFCB;
constexpr unsigned long long IS_PED_ARMED = 0x475768A975D5AD17;
constexpr unsigned long long IS_PED_BEING_STUNNED = 0x4FBACCE3B4138EE8;
constexpr unsigned long long IS_PED_COMPONENT_VARIATION_VALID = 0xE825F6B6CEA7671D;
constexpr unsigned long long IS_PED_DEAD_OR_DYING = 0x3317DEDB88C95038;
constexpr unsigned long long IS_PED_FALLING = 0xFB92A102F1C4DFA3;
constexpr unsigned long long IS_PED_FLEEING = 0xBBCCE00B381F8482;
constexpr unsigned long long IS_PED_HUMAN = 0xB980061DA992779D;
constexpr unsigned long long IS_PED_IN_ANY_HELI = 0x298B91AE825E5705;
constexpr unsigned long long IS_PED_IN_ANY_PLANE = 0x5FFF4CFC74D8FB80;
constexpr unsigned long long IS_PED_IN_ANY_VEHICLE = 0x997ABD671D25CA0B;
constexpr unsigned long long IS_PED_IN_COMBAT = 0x4859F1FC66A6278E;
constexpr unsigned long long IS_PED_IN_MELEE_COMBAT = 0x4E209B2C1EAD5159;
constexpr unsigned long long IS_PED_IN_VEHICLE = 0xA3EE4A07279BB9DB;
constexpr unsigned long long IS_PED_JUMPING = 0xCEDABC5900A0BF97;
constexpr unsigned long long IS_PED_MALE = 0x6D9F5FAA7488BA46;
constexpr unsigned long long IS_PED_ON_FOOT = 0x01FEE67DB37F59B2;
constexpr unsigned long long IS_PED_PERFORMING_MELEE_ACTION = 0xDCCA191DF9980FD7;
constexpr unsigned long long IS_PED_RAGDOLL = 0x47E4E977581C5B55;
constexpr unsigned long long IS_PED_RUNNING = 0xC5286FFC176F28A2;
constexpr unsigned long long IS_PED_RUNNING_MOBILE_PHONE_TASK = 0x2AFE52F782F25775;
constexpr unsigned long long IS_PED_SHOOTING = 0x34616828CD07F1A1;
constexpr unsigned long long IS_PED_SITTING_IN_VEHICLE = 0xA808AA1D79230FC2;
constexpr unsigned long long IS_PED_SPRINTING = 0x57E457CD2C0FC168;
constexpr unsigned long long IS_PED_STILL = 0xAC29253EEF8F0180;
constexpr unsigned long long IS_PED_SWIMMING = 0x9DE327631295B4C2;
constexpr unsigned long long IS_PED_USING_ANY_SCENARIO = 0x57AB4A3080F85143;
constexpr unsigned long long IS_PED_WEARING_HELMET = 0xF33BDFE19B309B19;
constexpr unsigned long long IS_PLAYER_BEING_ARRESTED = 0x388A47C51ABDAC8E;
constexpr unsigned long long IS_PLAYER_CONTROL_ON = 0x49C32D60007AFA47;
constexpr unsigned long long IS_PLAYER_DEAD = 0x424D4687FA1E5652;
constexpr unsigned long long IS_PLAYER_FREE_AIMING = 0x2E397FD2ECD37C87;
constexpr unsigned long long IS_PLAYER_FREE_AIMING_AT_ENTITY = 0x3C06B5C839B38F7B;
constexpr unsigned long long IS_PLAYER_PLAYING = 0x5E9564D8246B909A;
constexpr unsigned long long IS_PLAYER_SWITCH_IN_PROGRESS = 0xD9D2CFFF49FAB35F;
constexpr unsigned long long IS_SCREEN_FADED_OUT = 0xB16FCE9DDC7BA182;
constexpr unsigned long long IS_SPHERE_VISIBLE = 0xE33D59DA70B58FDF;
constexpr unsigned long long IS_THIS_MODEL_A_BICYCLE = 0xBF94DD42F63BDED2;
constexpr unsigned long long IS_THIS_MODEL_A_BIKE = 0xB50C0B0CEDC6CE84;
constexpr unsigned long long IS_THIS_MODEL_A_CAR = 0x7F6DB52EEFC96DF8;
constexpr unsigned long long IS_THIS_MODEL_A_HELI = 0xDCE4334788AF94EA;
constexpr unsigned long long IS_TOGGLE_MOD_ON = 0x84B233A8C8FC8AE7;
constexpr unsigned long long IS_USING_KEYBOARD_AND_MOUSE = 0xA571D46727E2B718;
constexpr unsigned long long IS_VEHICLE_A_CONVERTIBLE = 0x52F357A30698BCCE;
constexpr unsigned long long IS_VEHICLE_DRIVEABLE = 0x4C241E39B23DF959;
constexpr unsigned long long IS_VEHICLE_ON_ALL_WHEELS = 0xB104CD1BABF302E2;
constexpr unsigned long long IS_VEHICLE_SEAT_FREE = 0x22AC59A870E6A669;
constexpr unsigned long long IS_VEHICLE_SIREN_ON = 0x4C9BF537BE2634B2;
constexpr unsigned long long IS_VEHICLE_TYRE_BURST = 0xBA291848A0815CA9;
constexpr unsigned long long IS_WAYPOINT_ACTIVE = 0x1DD1F58F493F1DA5;
constexpr unsigned long long IS_WEAPON_VALID = 0x937C71165CF334B3;
constexpr unsigned long long LOAD_CLOUD_HAT = 0xFC4842A34657BFCB;
constexpr unsigned long long LOWER_CONVERTIBLE_ROOF = 0xDED51F703D0FA83D;
constexpr unsigned long long MODIFY_VEHICLE_TOP_SPEED = 0x93A3996368C94158;
constexpr unsigned long long MODIFY_WATER = 0xC443FD757C3BA637;
constexpr unsigned long long OVERRIDE_LODSCALE_THIS_FRAME = 0xA76359FC80B2438E;
constexpr unsigned long long PAUSE_CLOCK = 0x4055E40BD2DBEC1D;
constexpr unsigned long long PLACE_OBJECT_ON_GROUND_PROPERLY = 0x58A850EAEE20FAA3;
constexpr unsigned long long PLAYER_ID = 0x4F8644AF03D0E0D6;
constexpr unsigned long long PLAYER_PED_ID = 0xD80958FC74E988A6;
constexpr unsigned long long PLAY_PED_AMBIENT_SPEECH_NATIVE = 0x8E04FEDD28D42462;
constexpr unsigned long long PLAY_SOUND_FRONTEND = 0x67C540AA08E4A6F5;
constexpr unsigned long long RAISE_CONVERTIBLE_ROOF = 0x8F5FB35D7E88FC70;
constexpr unsigned long long REMOVE_ALL_PED_WEAPONS = 0xF25DF915FA38C5F3;
constexpr unsigned long long REMOVE_BLIP = 0x86A652570E5F25DD;
constexpr unsigned long long REMOVE_MODEL_HIDE = 0xD9E3006FB3CBD765;
constexpr unsigned long long REMOVE_PED_FROM_GROUP = 0xED74007FFB146BC2;
constexpr unsigned long long REMOVE_PED_HELMET = 0xA7B2458D0AD6DED8;
constexpr unsigned long long REMOVE_SCRIPT_FIRE = 0x7FF548385680673F;
constexpr unsigned long long REMOVE_WEAPON_FROM_PED = 0x4899CB088EDF59B8;
constexpr unsigned long long RENDER_SCRIPT_CAMS = 0x07E5B515DB0636FC;
constexpr unsigned long long REQUEST_ANIM_DICT = 0xD3BD40951412FEF6;
constexpr unsigned long long REQUEST_ANIM_SET = 0x6EA47DAE7FAD0EED;
constexpr unsigned long long REQUEST_CLIP_SET = 0xD2A71E1A77418A49;
constexpr unsigned long long REQUEST_COLLISION_AT_COORD = 0x07503F7948F491A7;
constexpr unsigned long long REQUEST_MODEL = 0x963D27A58DF860AC;
constexpr unsigned long long REQUEST_STREAMED_TEXTURE_DICT = 0xDFA2EF8E04127DD5;
constexpr unsigned long long REQUEST_WEAPON_ASSET = 0x5443438F033E29C3;
constexpr unsigned long long RESET_PED_MOVEMENT_CLIPSET = 0xAA74EC0CB0AAEA2C;
constexpr unsigned long long RESET_PED_STRAFE_CLIPSET = 0x20510814175EA477;
constexpr unsigned long long RESET_PLAYER_STAMINA = 0xA6F312FCCE9C1DFE;
constexpr unsigned long long SET_BIGMAP_ACTIVE = 0x231C8F89D0539D8F;
constexpr unsigned long long SET_BLIP_ALPHA = 0x45FF974EEE1C8734;
constexpr unsigned long long SET_BLIP_AS_SHORT_RANGE = 0xBE8BE4FE60E27B72;
constexpr unsigned long long SET_BLIP_COLOUR = 0x03D7FB09E75D6B7E;
constexpr unsigned long long SET_BLIP_COORDS = 0xAE2AF67E9D9AF65D;
constexpr unsigned long long SET_BLIP_FLASHES = 0xB14552383D39CE3E;
constexpr unsigned long long SET_BLIP_ROUTE = 0x4F7D8A9BFB0B43E9;
constexpr unsigned long long SET_BLIP_ROUTE_COLOUR = 0x837155CD2F63DA09;
constexpr unsigned long long SET_BLIP_SPRITE = 0xDF735600A4696DAF;
constexpr unsigned long long SET_BLOCKING_OF_NON_TEMPORARY_EVENTS = 0x9F8AA94D6D97DBF4;
constexpr unsigned long long SET_CAM_ACTIVE = 0x026FB97D0A425F84;
constexpr unsigned long long SET_CAM_COORD = 0x4D41783FB745E42E;
constexpr unsigned long long SET_CAM_DOF_STRENGTH = 0x5EE29B4D7D5DF897;
constexpr unsigned long long SET_CAM_FAR_DOF = 0xEDD91296CD01AEE0;
constexpr unsigned long long SET_CAM_FOV = 0xB13C14F66A00D047;
constexpr unsigned long long SET_CAM_NEAR_DOF = 0x3FA4BF0A7AB7DE2C;
constexpr unsigned long long SET_CAM_ROT = 0x85973643155D0B07;
constexpr unsigned long long SET_CLOCK_TIME = 0x47C3B5848C3E45D8;
constexpr unsigned long long SET_CURRENT_PED_WEAPON = 0xADF692B254977C0C;
constexpr unsigned long long SET_DRIVER_ABILITY = 0xB195FFA8042FC5C3;
constexpr unsigned long long SET_DRIVER_AGGRESSIVENESS = 0xA731F608CA104E3C;
constexpr unsigned long long SET_DRIVE_TASK_CRUISE_SPEED = 0x5C9B84BD7D31D908;
constexpr unsigned long long SET_ENTITY_AS_MISSION_ENTITY = 0xAD738C3085FE7E11;
constexpr unsigned long long SET_ENTITY_AS_NO_LONGER_NEEDED = 0xB736A491E64A32CF;
constexpr unsigned long long SET_ENTITY_COLLISION = 0x1A9205C1B9EE827F;
constexpr unsigned long long SET_ENTITY_COORDS = 0x06843DA7060A026B;
constexpr unsigned long long SET_ENTITY_COORDS_NO_OFFSET = 0x239A3351AC1DA385;
constexpr unsigned long long SET_ENTITY_HEADING = 0x8E2530AA8ADA980E;
constexpr unsigned long long SET_ENTITY_HEALTH = 0x6B76DC1F3AE6E6A3;
constexpr unsigned long long SET_ENTITY_INVINCIBLE = 0x3882114BDE571AD4;
constexpr unsigned long long SET_ENTITY_MAX_SPEED = 0x0E46A3FCBDE2A1B1;
constexpr unsigned long long SET_ENTITY_NO_COLLISION_ENTITY = 0xA53ED5520C07654A;
constexpr unsigned long long SET_ENTITY_PROOFS = 0xFAEE099C6F890BB8;
constexpr unsigned long long SET_ENTITY_ROTATION = 0x8524A8B0171D5E07;
constexpr unsigned long long SET_ENTITY_VELOCITY = 0x1C99BB7B6E96D16F;
constexpr unsigned long long SET_ENTITY_VISIBLE = 0xEA1C610A04DB6BBB;
constexpr unsigned long long SET_EVERYONE_IGNORE_PLAYER = 0x8EEDA153AD141BA4;
constexpr unsigned long long SET_EXPLOSIVE_AMMO_THIS_FRAME = 0xA66C71C98D5F2CFB;
constexpr unsigned long long SET_EXPLOSIVE_MELEE_THIS_FRAME = 0xFF1BED81BFDC0FE0;
constexpr unsigned long long SET_FIRE_AMMO_THIS_FRAME = 0x11879CDD803D30F4;
constexpr unsigned long long SET_FOCUS_POS_AND_VEL = 0xBB7454BAFF08FE25;
constexpr unsigned long long SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE = 0xA87E00932DB4D85D;
constexpr unsigned long long SET_GAMEPLAY_ENTITY_HINT = 0x189E955A8313E298;
constexpr unsigned long long SET_GAMEPLAY_HINT_CAMERA_RELATIVE_SIDE_OFFSET = 0x5D7B620DAE436138;
constexpr unsigned long long SET_GAMEPLAY_HINT_CAMERA_RELATIVE_VERTICAL_OFFSET = 0xC92717EF615B6704;
constexpr unsigned long long SET_GAMEPLAY_HINT_FOLLOW_DISTANCE_SCALAR = 0xF8BDBF3D573049A1;
constexpr unsigned long long SET_GAMEPLAY_HINT_FOV = 0x513403FB9C56211F;
constexpr unsigned long long SET_GRAVITY_LEVEL = 0x740E14FAD5842351;
constexpr unsigned long long SET_GROUP_SEPARATION_RANGE = 0x4102C7858CFEE4E4;
constexpr unsigned long long SET_HELI_BLADES_FULL_SPEED = 0xA178472EBB8AE60D;
constexpr unsigned long long SET_MAX_WANTED_LEVEL = 0xAA5F02DB48D704B9;
constexpr unsigned long long SET_MOBILE_PHONE_RADIO_STATE = 0xBF286C554784F3DF;
constexpr unsigned long long SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY = 0x1098355A16064BB3;
constexpr unsigned long long SET_MODEL_AS_NO_LONGER_NEEDED = 0xE532F5D78798DAAB;
constexpr unsigned long long SET_NITROUS_IS_ACTIVE = 0x9E566EA551F4F1A6;
constexpr unsigned long long SET_NITROUS_IS_VISIBLE = 0x465EEA70AF251045;
constexpr unsigned long long SET_OVERRIDE_TRACTION_LOSS_MULTIPLIER = 0xAFD262ACCA64479A;
constexpr unsigned long long SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME = 0xEAE6DCC7EEE3DB1D;
constexpr unsigned long long SET_PED_ACCURACY = 0x7AEFB85C1D49DEB6;
constexpr unsigned long long SET_PED_ALERTNESS = 0xDBA71115ED9941A6;
constexpr unsigned long long SET_PED_ARMOUR = 0xCEA04D83135264CC;
constexpr unsigned long long SET_PED_AS_GROUP_MEMBER = 0x9F3480FE65DB31B5;
constexpr unsigned long long SET_PED_AS_NO_LONGER_NEEDED = 0x2595DD4236549CE3;
constexpr unsigned long long SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE = 0x7A6535691B477C48;
constexpr unsigned long long SET_PED_CAN_RAGDOLL = 0xB128377056A54E2A;
constexpr unsigned long long SET_PED_CAN_TELEPORT_TO_GROUP_LEADER = 0x2E2F4240B3F24647;
constexpr unsigned long long SET_PED_COMBAT_ABILITY = 0xC7622C0D36B2FDA8;
constexpr unsigned long long SET_PED_COMBAT_ATTRIBUTES = 0x9F7794730795E019;
constexpr unsigned long long SET_PED_COMBAT_MOVEMENT = 0x4D9CA1009AFBD057;
constexpr unsigned long long SET_PED_COMPONENT_VARIATION = 0x262B14F48D29DE80;
constexpr unsigned long long SET_PED_CONFIG_FLAG = 0x1913FE4CBF41C463;
constexpr unsigned long long SET_PED_DEFAULT_COMPONENT_VARIATION = 0x45EEE61580806D63;
constexpr unsigned long long SET_PED_DENSITY_MULTIPLIER_THIS_FRAME = 0x95E3D6257B166CF2;
constexpr unsigned long long SET_PED_DIES_WHEN_INJURED = 0x5BA7919BED300023;
constexpr unsigned long long SET_PED_FLEE_ATTRIBUTES = 0x70A2D1137C8ED7C9;
constexpr unsigned long long SET_PED_INFINITE_AMMO_CLIP = 0x183DADC6AA953186;
constexpr unsigned long long SET_PED_INTO_VEHICLE = 0xF75B0D629E1C063D;
constexpr unsigned long long SET_PED_KEEP_TASK = 0x971D38760FBC02EF;
constexpr unsigned long long SET_PED_MAX_HEALTH = 0xF5F6378C4F3419D3;
constexpr unsigned long long SET_PED_MOVEMENT_CLIPSET = 0xAF8A94EDE7712BEF;
constexpr unsigned long long SET_PED_MOVE_RATE_OVERRIDE = 0x085BF80FA50A39D1;
constexpr unsigned long long SET_PED_NEVER_LEAVES_GROUP = 0x3DBFC55D5C9BB447;
constexpr unsigned long long SET_PED_PROP_INDEX = 0x93376B65A266EB5F;
constexpr unsigned long long SET_PED_RANDOM_COMPONENT_VARIATION = 0xC8A9481A01E63C28;
constexpr unsigned long long SET_PED_RELATIONSHIP_GROUP_HASH = 0xC80A74AC829DDD92;
constexpr unsigned long long SET_PED_STRAFE_CLIPSET = 0x29A28F3F8CF6D854;
constexpr unsigned long long SET_PED_SUFFERS_CRITICAL_HITS = 0xEBD76F2359F190AC;
constexpr unsigned long long SET_PED_SWEAT = 0x27B0405F59637D1F;
constexpr unsigned long long SET_PED_TO_RAGDOLL = 0xAE99FB955581844A;
constexpr unsigned long long SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER = 0x5DB660B38DD98A31;
constexpr unsigned long long SET_PLAYER_INVINCIBLE = 0x239528EACDC3E7DE;
constexpr unsigned long long SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER = 0x4A3DC7ECCC321032;
constexpr unsigned long long SET_PLAYER_MELEE_WEAPON_DEFENSE_MODIFIER = 0xAE540335B4ABC4E2;
constexpr unsigned long long SET_PLAYER_MODEL = 0x00A1CADD00108836;
constexpr unsigned long long SET_PLAYER_NOISE_MULTIPLIER = 0xDB89EF50FF25FCE9;
constexpr unsigned long long SET_PLAYER_WANTED_CENTRE_POSITION = 0x520E541A97A13354;
constexpr unsigned long long SET_PLAYER_WANTED_LEVEL = 0x39FF19C64EF7DA5B;
constexpr unsigned long long SET_PLAYER_WANTED_LEVEL_NOW = 0xE0A7D1E497FFCD6F;
constexpr unsigned long long SET_PLAYER_WEAPON_DAMAGE_MODIFIER = 0xCE07B9F7817AADA3;
constexpr unsigned long long SET_PLAYER_WEAPON_DEFENSE_MODIFIER = 0x2D83BC011CA14A3C;
constexpr unsigned long long SET_POLICE_IGNORE_PLAYER = 0x32C62AA929C2DA6A;
constexpr unsigned long long SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME = 0xB3B3359379FE77D3;
constexpr unsigned long long SET_RELATIONSHIP_BETWEEN_GROUPS = 0xBF25EB89375A37AD;
constexpr unsigned long long SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER = 0x6DB47AA77FD94E09;
constexpr unsigned long long SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME = 0x7A556143A1C03898;
constexpr unsigned long long SET_SEETHROUGH = 0x7E08924259E08CE0;
constexpr unsigned long long SET_SUPER_JUMP_THIS_FRAME = 0x57FFF03E423A4C0B;
constexpr unsigned long long SET_SWIM_MULTIPLIER_FOR_PLAYER = 0xA91C6F0FF7D16A13;
constexpr unsigned long long SET_TEXT_CENTRE = 0xC02F4DBFB51D988B;
constexpr unsigned long long SET_TEXT_COLOUR = 0xBE6B23FFA53FB442;
constexpr unsigned long long SET_TEXT_DROPSHADOW = 0x465C84BC39F1C351;
constexpr unsigned long long SET_TEXT_FONT = 0x66E0276CC5F6B9DA;
constexpr unsigned long long SET_TEXT_RIGHT_JUSTIFY = 0x6B3C4650BC8BEE47;
constexpr unsigned long long SET_TEXT_SCALE = 0x07C837F9A01C34C9;
constexpr unsigned long long SET_TEXT_WRAP = 0x63145D9C883A1A70;
constexpr unsigned long long SET_TIMECYCLE_MODIFIER = 0x2C933ABF17A1DF41;
constexpr unsigned long long SET_TIMECYCLE_MODIFIER_STRENGTH = 0x82E7FFCD5B2326B3;
constexpr unsigned long long SET_TIME_SCALE = 0x1D408577D440E81E;
constexpr unsigned long long SET_USE_HI_DOF = 0xA13B0222F3D94A94;
constexpr unsigned long long SET_VEHICLE_ALARM = 0xCDE5E70C1DDB954C;
constexpr unsigned long long SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED = 0x4C7028F78FFD3681;
constexpr unsigned long long SET_VEHICLE_COLOURS = 0x4F1D4BE3A7F24601;
constexpr unsigned long long SET_VEHICLE_CUSTOM_PRIMARY_COLOUR = 0x7141766F91D15BEA;
constexpr unsigned long long SET_VEHICLE_CUSTOM_SECONDARY_COLOUR = 0x36CED73BFED89754;
constexpr unsigned long long SET_VEHICLE_DAMAGE = 0xA1DD317EA8FD4F29;
constexpr unsigned long long SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME = 0x245A6883D966D537;
constexpr unsigned long long SET_VEHICLE_DIRT_LEVEL = 0x79D3B596FE44EE8B;
constexpr unsigned long long SET_VEHICLE_DOORS_LOCKED = 0xB664292EAECF7FA6;
constexpr unsigned long long SET_VEHICLE_DOORS_SHUT = 0x781B3D62BB013EF5;
constexpr unsigned long long SET_VEHICLE_DOOR_BROKEN = 0xD4D4F6A4AB575A33;
constexpr unsigned long long SET_VEHICLE_DOOR_OPEN = 0x7C65DAC73C35C862;
constexpr unsigned long long SET_VEHICLE_DOOR_SHUT = 0x93D9BD300D7789E5;
constexpr unsigned long long SET_VEHICLE_ENGINE_HEALTH = 0x45F6D8EEF34ABEF1;
constexpr unsigned long long SET_VEHICLE_ENGINE_ON = 0x2497C4717C8B881E;
constexpr unsigned long long SET_VEHICLE_FIXED = 0x115722B1B9C14C1C;
constexpr unsigned long long SET_VEHICLE_FORWARD_SPEED = 0xAB54A438726D25D5;
constexpr unsigned long long SET_VEHICLE_FULLBEAM = 0x8B7FD87F0DDB421E;
constexpr unsigned long long SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER = 0x2B5F9D2AF1F1722D;
constexpr unsigned long long SET_VEHICLE_INDICATOR_LIGHTS = 0xB5D45264751B7DF0;
constexpr unsigned long long SET_VEHICLE_LIGHTS = 0x34E710FF01247C5A;
constexpr unsigned long long SET_VEHICLE_MOD = 0x6AF0636DDEDCB6DD;
constexpr unsigned long long SET_VEHICLE_MOD_KIT = 0x1F2AA07F00B3217A;
constexpr unsigned long long SET_VEHICLE_NUMBER_PLATE_TEXT = 0x95A88F0B409CDA47;
constexpr unsigned long long SET_VEHICLE_ON_GROUND_PROPERLY = 0x49733E92263139D1;
constexpr unsigned long long SET_VEHICLE_RADIO_LOUD = 0xBB6F1CAEC68B0BCE;
constexpr unsigned long long SET_VEHICLE_SEARCHLIGHT = 0x14E85C5EE7A4D542;
constexpr unsigned long long SET_VEHICLE_SIREN = 0xF4924635A19EB37D;
constexpr unsigned long long SET_VEHICLE_STEER_BIAS = 0x42A8EC77D5150CBE;
constexpr unsigned long long SET_VEHICLE_TYRES_CAN_BURST = 0xEB9DC3C7D8596C46;
constexpr unsigned long long SET_VEHICLE_TYRE_BURST = 0xEC6A202EE4960385;
constexpr unsigned long long SET_VEHICLE_TYRE_SMOKE_COLOR = 0xB5BA80F839791C0F;
constexpr unsigned long long SET_VEHICLE_UNDRIVEABLE = 0x8ABA6AF54B942B95;
constexpr unsigned long long SET_VEHICLE_WHEELS_CAN_BREAK = 0x29B18B4FD460CA8F;
constexpr unsigned long long SET_VEHICLE_WINDOW_TINT = 0x57C51E6BAD752696;
constexpr unsigned long long SET_VEH_RADIO_STATION = 0x1B9C0099CB942AC6;
constexpr unsigned long long SET_WEATHER_TYPE_NOW_PERSIST = 0xED712CA327900C8A;
constexpr unsigned long long SET_WEATHER_TYPE_OVERTIME_PERSIST = 0xFB5045B7C42B75BF;
constexpr unsigned long long SET_WIDESCREEN_BORDERS = 0xDCD4EA924F42D01A;
constexpr unsigned long long SET_WIND_DIRECTION = 0xEB0F4468467B4528;
constexpr unsigned long long SET_WIND_SPEED = 0xEE09ECEDBABE47FC;
constexpr unsigned long long SHAKE_CAM = 0x6A25241C340D3822;
constexpr unsigned long long SHAKE_GAMEPLAY_CAM = 0xFD55E49555E017CF;
constexpr unsigned long long SHOOT_SINGLE_BULLET_BETWEEN_COORDS = 0x867654CBC7606F2C;
constexpr unsigned long long SKIP_RADIO_FORWARD = 0x6DDBBDD98E2E9C25;
constexpr unsigned long long SMASH_VEHICLE_WINDOW = 0x9E5B5E4D2CCD2259;
constexpr unsigned long long SPECIAL_ABILITY_FILL_METER = 0x3DACA8DDC6FD4980;
constexpr unsigned long long START_ENTITY_FIRE = 0xF6A9D9708F6F23DF;
constexpr unsigned long long START_SCRIPT_FIRE = 0x6B83617E04503888;
constexpr unsigned long long START_SHAPE_TEST_LOS_PROBE = 0x7EE9F5D83DD4F90E;
constexpr unsigned long long START_VEHICLE_ALARM = 0xB8FF7AB45305C345;
constexpr unsigned long long START_VEHICLE_HORN = 0x9C8C6504B5B63D2C;
constexpr unsigned long long STAT_GET_INT = 0x767FBC2AC802EF3D;
constexpr unsigned long long STAT_SET_INT = 0xB3271D7AB655B441;
constexpr unsigned long long STOP_ANIM_TASK = 0x97FF36A1D40EA00A;
constexpr unsigned long long STOP_CAM_SHAKING = 0xBDECF64367884AC3;
constexpr unsigned long long STOP_ENTITY_FIRE = 0x7F0DD2EBBB651AFF;
constexpr unsigned long long STOP_GAMEPLAY_CAM_SHAKING = 0x0EF93E9F3D08C178;
constexpr unsigned long long STOP_GAMEPLAY_HINT = 0xF46C581C61718916;
constexpr unsigned long long TASK_AIM_GUN_AT_COORD = 0x6671F3EEC681BDA1;
constexpr unsigned long long TASK_AIM_GUN_AT_ENTITY = 0x9B53BB6E8943AF53;
constexpr unsigned long long TASK_BOAT_MISSION = 0x15C86013127CE63F;
constexpr unsigned long long TASK_CHAT_TO_PED = 0x8C338E0263E4FD19;
constexpr unsigned long long TASK_CLEAR_LOOK_AT = 0x0F804F1DB19B9689;
constexpr unsigned long long TASK_CLIMB = 0x89D9FCC2435112F1;
constexpr unsigned long long TASK_COMBAT_PED = 0xF166E48407BAC484;
constexpr unsigned long long TASK_COWER = 0x3EB1FE9E8E908E15;
constexpr unsigned long long TASK_ENTER_VEHICLE = 0xC20E50AA46D09CA8;
constexpr unsigned long long TASK_FOLLOW_NAV_MESH_TO_COORD = 0x15D3A79D4E44B913;
constexpr unsigned long long TASK_FOLLOW_TO_OFFSET_OF_ENTITY = 0x304AE42E357B8C7E;
constexpr unsigned long long TASK_GO_STRAIGHT_TO_COORD = 0xD76B57B44F1E6F8B;
constexpr unsigned long long TASK_GO_TO_COORD_ANY_MEANS = 0x5BC448CB78FA3E88;
constexpr unsigned long long TASK_GO_TO_ENTITY = 0x6A071245EB0D1882;
constexpr unsigned long long TASK_HANDS_UP = 0xF2EAB31979A7F910;
constexpr unsigned long long TASK_HELI_MISSION = 0xDAD029E187A2BEB4;
constexpr unsigned long long TASK_LEAVE_ANY_VEHICLE = 0x504D54DF3F6F2247;
constexpr unsigned long long TASK_LEAVE_VEHICLE = 0xD3DBCE61A490BE02;
constexpr unsigned long long TASK_LOOK_AT_COORD = 0x6FA46612594F7973;
constexpr unsigned long long TASK_LOOK_AT_ENTITY = 0x69F4BE8C8CC4796C;
constexpr unsigned long long TASK_PLAY_ANIM = 0xEA47FE3719165B94;
constexpr unsigned long long TASK_SMART_FLEE_COORD = 0x94587F17E9C365D5;
constexpr unsigned long long TASK_SMART_FLEE_PED = 0x22B0D0E37CCB840D;
constexpr unsigned long long TASK_STAND_STILL = 0x919BE13EED931959;
constexpr unsigned long long TASK_START_SCENARIO_AT_POSITION = 0xFA4EFC79F69D4F07;
constexpr unsigned long long TASK_START_SCENARIO_IN_PLACE = 0x142A02425FF02BD9;
constexpr unsigned long long TASK_TURN_PED_TO_FACE_COORD = 0x1DDA930A0AC38571;
constexpr unsigned long long TASK_TURN_PED_TO_FACE_ENTITY = 0x5AD23D40115353AC;
constexpr unsigned long long TASK_USE_MOBILE_PHONE_TIMED = 0x5EE02954A14C69DB;
constexpr unsigned long long TASK_USE_NEAREST_SCENARIO_TO_COORD = 0x277F471BA9DB000B;
constexpr unsigned long long TASK_VEHICLE_CHASE = 0x3C08A8E30363B353;
constexpr unsigned long long TASK_VEHICLE_DRIVE_TO_COORD = 0xE2A2AA2F659D77A7;
constexpr unsigned long long TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE = 0x158BB33F920D360C;
constexpr unsigned long long TASK_VEHICLE_DRIVE_WANDER = 0x480142959D337D00;
constexpr unsigned long long TASK_VEHICLE_ESCORT = 0x0FA6E4B75F302400;
constexpr unsigned long long TASK_VEHICLE_MISSION = 0x659427E0EF36BCDE;
constexpr unsigned long long TASK_VEHICLE_TEMP_ACTION = 0xC429DCEEB339E129;
constexpr unsigned long long TASK_WANDER_IN_AREA = 0xE054346CA3A0F315;
constexpr unsigned long long TASK_WANDER_STANDARD = 0xBB9CE077274F6A1B;
constexpr unsigned long long TOGGLE_VEHICLE_MOD = 0x2A1F4F37F95BAD08;
constexpr unsigned long long TRIGGER_SCREENBLUR_FADE_IN = 0xA328A24AAA6B7FDC;
constexpr unsigned long long TRIGGER_SCREENBLUR_FADE_OUT = 0xEFACC8AEF94430D5;
constexpr unsigned long long UNLOAD_ALL_CLOUD_HATS = 0x957E790EA1727B64;
constexpr unsigned long long WATER_OVERRIDE_SET_OCEANWAVEAMPLITUDE = 0x405591EC8FD9096D;
constexpr unsigned long long WATER_OVERRIDE_SET_OCEANWAVEMAXAMPLITUDE = 0xB3E6360DDE733E82;
constexpr unsigned long long WATER_OVERRIDE_SET_OCEANWAVEMINAMPLITUDE = 0xF751B16FB32ABC1D;
constexpr unsigned long long WATER_OVERRIDE_SET_SHOREWAVEAMPLITUDE = 0xB8F87EAD7533B176;
constexpr unsigned long long WATER_OVERRIDE_SET_SHOREWAVEMAXAMPLITUDE = 0xA7A1127490312C36;
constexpr unsigned long long WATER_OVERRIDE_SET_STRENGTH = 0xC54A08C85AE4D410;
}
namespace g {
inline void ACTIVATE_PHYSICS(int a0) { return call<void>(id::ACTIVATE_PHYSICS, a0); }
inline void ADD_AMMO_TO_PED(int a0, unsigned a1, int a2) { return call<void>(id::ADD_AMMO_TO_PED, a0, a1, a2); }
inline int ADD_BLIP_FOR_COORD(float a0, float a1, float a2) { return call<int>(id::ADD_BLIP_FOR_COORD, a0, a1, a2); }
inline int ADD_BLIP_FOR_ENTITY(int a0) { return call<int>(id::ADD_BLIP_FOR_ENTITY, a0); }
inline int ADD_BLIP_FOR_RADIUS(float a0, float a1, float a2, float a3) { return call<int>(id::ADD_BLIP_FOR_RADIUS, a0, a1, a2, a3); }
inline void ADD_EXPLOSION(float a0, float a1, float a2, int a3, float a4, bool a5, bool a6, float a7, bool a8) { return call<void>(id::ADD_EXPLOSION, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline bool ADD_RELATIONSHIP_GROUP(const char* a0, int* a1) { return call<bool>(id::ADD_RELATIONSHIP_GROUP, a0, a1); }
inline int ADD_SHOCKING_EVENT_AT_POSITION(int a0, float a1, float a2, float a3, float a4) { return call<int>(id::ADD_SHOCKING_EVENT_AT_POSITION, a0, a1, a2, a3, a4); }
inline void ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(const char* a0) { return call<void>(id::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, a0); }
inline void ADD_TEXT_COMPONENT_SUBSTRING_TEXT_LABEL_HASH_KEY(unsigned a0) { return call<void>(id::ADD_TEXT_COMPONENT_SUBSTRING_TEXT_LABEL_HASH_KEY, a0); }
inline void ADD_TO_CLOCK_TIME(int a0, int a1, int a2) { return call<void>(id::ADD_TO_CLOCK_TIME, a0, a1, a2); }
inline void ANIMPOSTFX_PLAY(const char* a0, int a1, bool a2) { return call<void>(id::ANIMPOSTFX_PLAY, a0, a1, a2); }
inline void ANIMPOSTFX_STOP(const char* a0) { return call<void>(id::ANIMPOSTFX_STOP, a0); }
inline void APPLY_DAMAGE_TO_PED(int a0, int a1, bool a2, int a3, unsigned a4) { return call<void>(id::APPLY_DAMAGE_TO_PED, a0, a1, a2, a3, a4); }
inline void APPLY_FORCE_TO_ENTITY(int a0, int a1, float a2, float a3, float a4, float a5, float a6, float a7, int a8, bool a9, bool a10, bool a11, bool a12, bool a13) { return call<void>(id::APPLY_FORCE_TO_ENTITY, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13); }
inline void APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(int a0, int a1, float a2, float a3, float a4, bool a5, bool a6, bool a7, bool a8) { return call<void>(id::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void APPLY_PED_DAMAGE_DECAL(int a0, int a1, float a2, float a3, float a4, float a5, float a6, int a7, bool a8, const char* a9) { return call<void>(id::APPLY_PED_DAMAGE_DECAL, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
inline void APPLY_PED_DAMAGE_PACK(int a0, const char* a1, float a2, float a3) { return call<void>(id::APPLY_PED_DAMAGE_PACK, a0, a1, a2, a3); }
inline void ATTACH_ENTITY_TO_ENTITY(int a0, int a1, int a2, float a3, float a4, float a5, float a6, float a7, float a8, bool a9, bool a10, bool a11, bool a12, int a13, bool a14, int a15) { return call<void>(id::ATTACH_ENTITY_TO_ENTITY, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15); }
inline void BEGIN_TEXT_COMMAND_DISPLAY_TEXT(const char* a0) { return call<void>(id::BEGIN_TEXT_COMMAND_DISPLAY_TEXT, a0); }
inline void BEGIN_TEXT_COMMAND_SET_BLIP_NAME(const char* a0) { return call<void>(id::BEGIN_TEXT_COMMAND_SET_BLIP_NAME, a0); }
inline void BEGIN_TEXT_COMMAND_THEFEED_POST(const char* a0) { return call<void>(id::BEGIN_TEXT_COMMAND_THEFEED_POST, a0); }
inline void CLEAR_AREA(float a0, float a1, float a2, float a3, bool a4, bool a5, bool a6, bool a7) { return call<void>(id::CLEAR_AREA, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void CLEAR_ENTITY_LAST_DAMAGE_ENTITY(int a0) { return call<void>(id::CLEAR_ENTITY_LAST_DAMAGE_ENTITY, a0); }
inline void CLEAR_FOCUS() { return call<void>(id::CLEAR_FOCUS); }
inline void CLEAR_NITROUS(int a0) { return call<void>(id::CLEAR_NITROUS, a0); }
inline void CLEAR_OVERRIDE_WEATHER() { return call<void>(id::CLEAR_OVERRIDE_WEATHER); }
inline void CLEAR_PED_BLOOD_DAMAGE(int a0) { return call<void>(id::CLEAR_PED_BLOOD_DAMAGE, a0); }
inline void CLEAR_PED_DAMAGE_DECAL_BY_ZONE(int a0, int a1, const char* a2) { return call<void>(id::CLEAR_PED_DAMAGE_DECAL_BY_ZONE, a0, a1, a2); }
inline void CLEAR_PED_ENV_DIRT(int a0) { return call<void>(id::CLEAR_PED_ENV_DIRT, a0); }
inline void CLEAR_PED_PROP(int a0, int a1, int a2) { return call<void>(id::CLEAR_PED_PROP, a0, a1, a2); }
inline void CLEAR_PED_TASKS(int a0) { return call<void>(id::CLEAR_PED_TASKS, a0); }
inline void CLEAR_PED_TASKS_IMMEDIATELY(int a0) { return call<void>(id::CLEAR_PED_TASKS_IMMEDIATELY, a0); }
inline void CLEAR_PLAYER_WANTED_LEVEL(int a0) { return call<void>(id::CLEAR_PLAYER_WANTED_LEVEL, a0); }
inline void CLEAR_TIMECYCLE_MODIFIER() { return call<void>(id::CLEAR_TIMECYCLE_MODIFIER); }
inline void CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR(int a0) { return call<void>(id::CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR, a0); }
inline void CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR(int a0) { return call<void>(id::CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR, a0); }
inline void CLEAR_WEATHER_TYPE_PERSIST() { return call<void>(id::CLEAR_WEATHER_TYPE_PERSIST); }
inline void CLONE_PED_TO_TARGET(int a0, int a1) { return call<void>(id::CLONE_PED_TO_TARGET, a0, a1); }
inline void CONTROL_LANDING_GEAR(int a0, int a1) { return call<void>(id::CONTROL_LANDING_GEAR, a0, a1); }
inline int CREATE_CAM(const char* a0, bool a1) { return call<int>(id::CREATE_CAM, a0, a1); }
inline void CREATE_MODEL_HIDE(float a0, float a1, float a2, float a3, unsigned a4, bool a5) { return call<void>(id::CREATE_MODEL_HIDE, a0, a1, a2, a3, a4, a5); }
inline int CREATE_OBJECT(unsigned a0, float a1, float a2, float a3, bool a4, bool a5, bool a6) { return call<int>(id::CREATE_OBJECT, a0, a1, a2, a3, a4, a5, a6); }
inline int CREATE_PED(int a0, unsigned a1, float a2, float a3, float a4, float a5, bool a6, bool a7) { return call<int>(id::CREATE_PED, a0, a1, a2, a3, a4, a5, a6, a7); }
inline int CREATE_RANDOM_PED(float a0, float a1, float a2) { return call<int>(id::CREATE_RANDOM_PED, a0, a1, a2); }
inline int CREATE_VEHICLE(unsigned a0, float a1, float a2, float a3, float a4, bool a5, bool a6, bool a7) { return call<int>(id::CREATE_VEHICLE, a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool DECOR_EXIST_ON(int a0, const char* a1) { return call<bool>(id::DECOR_EXIST_ON, a0, a1); }
inline void DELETE_ENTITY(int* a0) { return call<void>(id::DELETE_ENTITY, a0); }
inline void DESTROY_CAM(int a0, bool a1) { return call<void>(id::DESTROY_CAM, a0, a1); }
inline void DETACH_ENTITY(int a0, bool a1, bool a2) { return call<void>(id::DETACH_ENTITY, a0, a1, a2); }
inline void DISABLE_ALL_CONTROL_ACTIONS(int a0) { return call<void>(id::DISABLE_ALL_CONTROL_ACTIONS, a0); }
inline void DISABLE_CONTROL_ACTION(int a0, int a1, bool a2) { return call<void>(id::DISABLE_CONTROL_ACTION, a0, a1, a2); }
inline bool DOES_BLIP_EXIST(int a0) { return call<bool>(id::DOES_BLIP_EXIST, a0); }
inline bool DOES_ENTITY_EXIST(int a0) { return call<bool>(id::DOES_ENTITY_EXIST, a0); }
inline bool DOES_SCENARIO_EXIST_IN_AREA(float a0, float a1, float a2, float a3, bool a4) { return call<bool>(id::DOES_SCENARIO_EXIST_IN_AREA, a0, a1, a2, a3, a4); }
inline void DO_SCREEN_FADE_IN(int a0) { return call<void>(id::DO_SCREEN_FADE_IN, a0); }
inline void DO_SCREEN_FADE_OUT(int a0) { return call<void>(id::DO_SCREEN_FADE_OUT, a0); }
inline void DRAW_LIGHT_WITH_RANGE(float a0, float a1, float a2, int a3, int a4, int a5, float a6, float a7) { return call<void>(id::DRAW_LIGHT_WITH_RANGE, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void DRAW_MARKER(int a0, float a1, float a2, float a3, float a4, float a5, float a6, float a7, float a8, float a9, float a10, float a11, float a12, int a13, int a14, int a15, int a16, bool a17, bool a18, int a19, bool a20, const char* a21, const char* a22, bool a23) { return call<void>(id::DRAW_MARKER, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23); }
inline void DRAW_RECT(float a0, float a1, float a2, float a3, int a4, int a5, int a6, int a7, bool a8) { return call<void>(id::DRAW_RECT, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void DRAW_SPRITE(const char* a0, const char* a1, float a2, float a3, float a4, float a5, float a6, int a7, int a8, int a9, int a10, bool a11, int a12) { return call<void>(id::DRAW_SPRITE, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12); }
inline void END_TEXT_COMMAND_DISPLAY_TEXT(float a0, float a1, int a2) { return call<void>(id::END_TEXT_COMMAND_DISPLAY_TEXT, a0, a1, a2); }
inline void END_TEXT_COMMAND_SET_BLIP_NAME(int a0) { return call<void>(id::END_TEXT_COMMAND_SET_BLIP_NAME, a0); }
inline int END_TEXT_COMMAND_THEFEED_POST_TICKER(bool a0, bool a1) { return call<int>(id::END_TEXT_COMMAND_THEFEED_POST_TICKER, a0, a1); }
inline void EXPLODE_VEHICLE(int a0, bool a1, bool a2) { return call<void>(id::EXPLODE_VEHICLE, a0, a1, a2); }
inline void FORCE_GROUND_SNOW_PASS(bool a0) { return call<void>(id::FORCE_GROUND_SNOW_PASS, a0); }
inline void FREEZE_ENTITY_POSITION(int a0, bool a1) { return call<void>(id::FREEZE_ENTITY_POSITION, a0, a1); }
inline void FULLY_CHARGE_NITROUS(int a0) { return call<void>(id::FULLY_CHARGE_NITROUS, a0); }
inline bool GET_AMMO_IN_CLIP(int a0, unsigned a1, int* a2) { return call<bool>(id::GET_AMMO_IN_CLIP, a0, a1, a2); }
inline int GET_AMMO_IN_PED_WEAPON(int a0, unsigned a1) { return call<int>(id::GET_AMMO_IN_PED_WEAPON, a0, a1); }
inline float GET_ASPECT_RATIO(bool a0) { return call<float>(id::GET_ASPECT_RATIO, a0); }
inline int GET_BLIP_FROM_ENTITY(int a0) { return call<int>(id::GET_BLIP_FROM_ENTITY, a0); }
inline Vec3 GET_BLIP_INFO_ID_COORD(int a0) { return call<Vec3>(id::GET_BLIP_INFO_ID_COORD, a0); }
inline int GET_CLOCK_DAY_OF_MONTH() { return call<int>(id::GET_CLOCK_DAY_OF_MONTH); }
inline int GET_CLOCK_DAY_OF_WEEK() { return call<int>(id::GET_CLOCK_DAY_OF_WEEK); }
inline int GET_CLOCK_HOURS() { return call<int>(id::GET_CLOCK_HOURS); }
inline int GET_CLOCK_MINUTES() { return call<int>(id::GET_CLOCK_MINUTES); }
inline int GET_CLOCK_MONTH() { return call<int>(id::GET_CLOCK_MONTH); }
inline int GET_CLOCK_YEAR() { return call<int>(id::GET_CLOCK_YEAR); }
inline bool GET_CLOSEST_FIRE_POS(Vec3* a0, float a1, float a2, float a3) { return call<bool>(id::GET_CLOSEST_FIRE_POS, a0, a1, a2, a3); }
inline int GET_CLOSEST_OBJECT_OF_TYPE(float a0, float a1, float a2, float a3, unsigned a4, bool a5, bool a6, bool a7) { return call<int>(id::GET_CLOSEST_OBJECT_OF_TYPE, a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(float a0, float a1, float a2, Vec3* a3, float* a4, int a5, float a6, float a7) { return call<bool>(id::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING, a0, a1, a2, a3, a4, a5, a6, a7); }
inline float GET_CONTROL_NORMAL(int a0, int a1) { return call<float>(id::GET_CONTROL_NORMAL, a0, a1); }
inline int GET_CONVERTIBLE_ROOF_STATE(int a0) { return call<int>(id::GET_CONVERTIBLE_ROOF_STATE, a0); }
inline float GET_DISABLED_CONTROL_NORMAL(int a0, int a1) { return call<float>(id::GET_DISABLED_CONTROL_NORMAL, a0, a1); }
inline const char* GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(unsigned a0) { return call<const char*>(id::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL, a0); }
inline unsigned GET_DLC_VEHICLE_MODEL(int a0) { return call<unsigned>(id::GET_DLC_VEHICLE_MODEL, a0); }
inline int GET_ENTITY_BONE_INDEX_BY_NAME(int a0, const char* a1) { return call<int>(id::GET_ENTITY_BONE_INDEX_BY_NAME, a0, a1); }
inline Vec3 GET_ENTITY_COORDS(int a0, bool a1) { return call<Vec3>(id::GET_ENTITY_COORDS, a0, a1); }
inline Vec3 GET_ENTITY_FORWARD_VECTOR(int a0) { return call<Vec3>(id::GET_ENTITY_FORWARD_VECTOR, a0); }
inline float GET_ENTITY_HEADING(int a0) { return call<float>(id::GET_ENTITY_HEADING, a0); }
inline int GET_ENTITY_HEALTH(int a0) { return call<int>(id::GET_ENTITY_HEALTH, a0); }
inline int GET_ENTITY_MAX_HEALTH(int a0) { return call<int>(id::GET_ENTITY_MAX_HEALTH, a0); }
inline unsigned GET_ENTITY_MODEL(int a0) { return call<unsigned>(id::GET_ENTITY_MODEL, a0); }
inline float GET_ENTITY_PITCH(int a0) { return call<float>(id::GET_ENTITY_PITCH, a0); }
inline bool GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(int a0, int* a1) { return call<bool>(id::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT, a0, a1); }
inline float GET_ENTITY_ROLL(int a0) { return call<float>(id::GET_ENTITY_ROLL, a0); }
inline Vec3 GET_ENTITY_ROTATION(int a0, int a1) { return call<Vec3>(id::GET_ENTITY_ROTATION, a0, a1); }
inline Vec3 GET_ENTITY_ROTATION_VELOCITY(int a0) { return call<Vec3>(id::GET_ENTITY_ROTATION_VELOCITY, a0); }
inline float GET_ENTITY_SPEED(int a0) { return call<float>(id::GET_ENTITY_SPEED, a0); }
inline Vec3 GET_ENTITY_SPEED_VECTOR(int a0, bool a1) { return call<Vec3>(id::GET_ENTITY_SPEED_VECTOR, a0, a1); }
inline float GET_ENTITY_SUBMERGED_LEVEL(int a0) { return call<float>(id::GET_ENTITY_SUBMERGED_LEVEL, a0); }
inline Vec3 GET_ENTITY_VELOCITY(int a0) { return call<Vec3>(id::GET_ENTITY_VELOCITY, a0); }
inline const char* GET_FILENAME_FOR_AUDIO_CONVERSATION(const char* a0) { return call<const char*>(id::GET_FILENAME_FOR_AUDIO_CONVERSATION, a0); }
inline Vec3 GET_FINAL_RENDERED_CAM_COORD() { return call<Vec3>(id::GET_FINAL_RENDERED_CAM_COORD); }
inline float GET_FINAL_RENDERED_CAM_FOV() { return call<float>(id::GET_FINAL_RENDERED_CAM_FOV); }
inline int GET_FIRST_BLIP_INFO_ID(int a0) { return call<int>(id::GET_FIRST_BLIP_INFO_ID, a0); }
inline int GET_FOLLOW_PED_CAM_VIEW_MODE() { return call<int>(id::GET_FOLLOW_PED_CAM_VIEW_MODE); }
inline float GET_FRAME_TIME() { return call<float>(id::GET_FRAME_TIME); }
inline Vec3 GET_GAMEPLAY_CAM_COORD() { return call<Vec3>(id::GET_GAMEPLAY_CAM_COORD); }
inline Vec3 GET_GAMEPLAY_CAM_ROT(int a0) { return call<Vec3>(id::GET_GAMEPLAY_CAM_ROT, a0); }
inline bool GET_GROUND_Z_FOR_3D_COORD(float a0, float a1, float a2, float* a3, bool a4, bool a5) { return call<bool>(id::GET_GROUND_Z_FOR_3D_COORD, a0, a1, a2, a3, a4, a5); }
inline int GET_INTERIOR_FROM_ENTITY(int a0) { return call<int>(id::GET_INTERIOR_FROM_ENTITY, a0); }
inline bool GET_IS_VEHICLE_ENGINE_RUNNING(int a0) { return call<bool>(id::GET_IS_VEHICLE_ENGINE_RUNNING, a0); }
inline int GET_LAST_PED_IN_VEHICLE_SEAT(int a0, int a1) { return call<int>(id::GET_LAST_PED_IN_VEHICLE_SEAT, a0, a1); }
inline const char* GET_MAKE_NAME_FROM_VEHICLE_MODEL(unsigned a0) { return call<const char*>(id::GET_MAKE_NAME_FROM_VEHICLE_MODEL, a0); }
inline int GET_MAX_WANTED_LEVEL() { return call<int>(id::GET_MAX_WANTED_LEVEL); }
inline bool GET_MISSION_FLAG() { return call<bool>(id::GET_MISSION_FLAG); }
inline void GET_MODEL_DIMENSIONS(unsigned a0, Vec3* a1, Vec3* a2) { return call<void>(id::GET_MODEL_DIMENSIONS, a0, a1, a2); }
inline const char* GET_NAME_OF_ZONE(float a0, float a1, float a2) { return call<const char*>(id::GET_NAME_OF_ZONE, a0, a1, a2); }
inline bool GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING(float a0, float a1, float a2, int a3, Vec3* a4, float* a5, int* a6, int a7, float a8, float a9) { return call<bool>(id::GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
inline int GET_NUMBER_OF_FIRES_IN_RANGE(float a0, float a1, float a2, float a3) { return call<int>(id::GET_NUMBER_OF_FIRES_IN_RANGE, a0, a1, a2, a3); }
inline int GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(int a0, int a1) { return call<int>(id::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS, a0, a1); }
inline int GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(int a0, int a1) { return call<int>(id::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS, a0, a1); }
inline int GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(int a0, int a1, int a2) { return call<int>(id::GET_NUMBER_OF_PED_TEXTURE_VARIATIONS, a0, a1, a2); }
inline int GET_NUM_DLC_VEHICLES() { return call<int>(id::GET_NUM_DLC_VEHICLES); }
inline int GET_NUM_VEHICLE_MODS(int a0, int a1) { return call<int>(id::GET_NUM_VEHICLE_MODS, a0, a1); }
inline Vec3 GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(int a0, float a1, float a2, float a3) { return call<Vec3>(id::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS, a0, a1, a2, a3); }
inline Vec3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(int a0, float a1, float a2, float a3) { return call<Vec3>(id::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, a0, a1, a2, a3); }
inline int GET_PED_ARMOUR(int a0) { return call<int>(id::GET_PED_ARMOUR, a0); }
inline Vec3 GET_PED_BONE_COORDS(int a0, int a1, float a2, float a3, float a4) { return call<Vec3>(id::GET_PED_BONE_COORDS, a0, a1, a2, a3, a4); }
inline int GET_PED_BONE_INDEX(int a0, int a1) { return call<int>(id::GET_PED_BONE_INDEX, a0, a1); }
inline int GET_PED_DRAWABLE_VARIATION(int a0, int a1) { return call<int>(id::GET_PED_DRAWABLE_VARIATION, a0, a1); }
inline int GET_PED_GROUP_INDEX(int a0) { return call<int>(id::GET_PED_GROUP_INDEX, a0); }
inline int GET_PED_IN_VEHICLE_SEAT(int a0, int a1, bool a2) { return call<int>(id::GET_PED_IN_VEHICLE_SEAT, a0, a1, a2); }
inline bool GET_PED_LAST_WEAPON_IMPACT_COORD(int a0, Vec3* a1) { return call<bool>(id::GET_PED_LAST_WEAPON_IMPACT_COORD, a0, a1); }
inline int GET_PED_NEARBY_PEDS(int a0, void* a1, int a2) { return call<int>(id::GET_PED_NEARBY_PEDS, a0, a1, a2); }
inline int GET_PED_NEARBY_VEHICLES(int a0, void* a1) { return call<int>(id::GET_PED_NEARBY_VEHICLES, a0, a1); }
inline int GET_PED_PALETTE_VARIATION(int a0, int a1) { return call<int>(id::GET_PED_PALETTE_VARIATION, a0, a1); }
inline int GET_PED_PROP_INDEX(int a0, int a1, int a2) { return call<int>(id::GET_PED_PROP_INDEX, a0, a1, a2); }
inline int GET_PED_PROP_TEXTURE_INDEX(int a0, int a1) { return call<int>(id::GET_PED_PROP_TEXTURE_INDEX, a0, a1); }
inline unsigned GET_PED_RELATIONSHIP_GROUP_HASH(int a0) { return call<unsigned>(id::GET_PED_RELATIONSHIP_GROUP_HASH, a0); }
inline int GET_PED_SOURCE_OF_DEATH(int a0) { return call<int>(id::GET_PED_SOURCE_OF_DEATH, a0); }
inline bool GET_PED_STEALTH_MOVEMENT(int a0) { return call<bool>(id::GET_PED_STEALTH_MOVEMENT, a0); }
inline int GET_PED_TEXTURE_VARIATION(int a0, int a1) { return call<int>(id::GET_PED_TEXTURE_VARIATION, a0, a1); }
inline int GET_PED_TYPE(int a0) { return call<int>(id::GET_PED_TYPE, a0); }
inline int GET_PLAYERS_LAST_VEHICLE() { return call<int>(id::GET_PLAYERS_LAST_VEHICLE); }
inline int GET_PLAYER_GROUP(int a0) { return call<int>(id::GET_PLAYER_GROUP, a0); }
inline float GET_PLAYER_SPRINT_TIME_REMAINING(int a0) { return call<float>(id::GET_PLAYER_SPRINT_TIME_REMAINING, a0); }
inline int GET_PLAYER_WANTED_LEVEL(int a0) { return call<int>(id::GET_PLAYER_WANTED_LEVEL, a0); }
inline unsigned GET_PREV_WEATHER_TYPE_HASH_NAME() { return call<unsigned>(id::GET_PREV_WEATHER_TYPE_HASH_NAME); }
inline float GET_RAIN_LEVEL() { return call<float>(id::GET_RAIN_LEVEL); }
inline int GET_RANDOM_INT_IN_RANGE(int a0, int a1) { return call<int>(id::GET_RANDOM_INT_IN_RANGE, a0, a1); }
inline bool GET_SAFE_COORD_FOR_PED(float a0, float a1, float a2, bool a3, Vec3* a4, int a5) { return call<bool>(id::GET_SAFE_COORD_FOR_PED, a0, a1, a2, a3, a4, a5); }
inline bool GET_SCREEN_COORD_FROM_WORLD_COORD(float a0, float a1, float a2, float* a3, float* a4) { return call<bool>(id::GET_SCREEN_COORD_FROM_WORLD_COORD, a0, a1, a2, a3, a4); }
inline unsigned GET_SELECTED_PED_WEAPON(int a0) { return call<unsigned>(id::GET_SELECTED_PED_WEAPON, a0); }
inline int GET_SHAPE_TEST_RESULT(int a0, int* a1, Vec3* a2, Vec3* a3, int* a4) { return call<int>(id::GET_SHAPE_TEST_RESULT, a0, a1, a2, a3, a4); }
inline void GET_STREET_NAME_AT_COORD(float a0, float a1, float a2, int* a3, int* a4) { return call<void>(id::GET_STREET_NAME_AT_COORD, a0, a1, a2, a3, a4); }
inline int GET_TIMECYCLE_MODIFIER_INDEX() { return call<int>(id::GET_TIMECYCLE_MODIFIER_INDEX); }
inline int GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC(int a0) { return call<int>(id::GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC, a0); }
inline float GET_VEHICLE_BODY_HEALTH(int a0) { return call<float>(id::GET_VEHICLE_BODY_HEALTH, a0); }
inline int GET_VEHICLE_CLASS_FROM_NAME(unsigned a0) { return call<int>(id::GET_VEHICLE_CLASS_FROM_NAME, a0); }
inline void GET_VEHICLE_COLOURS(int a0, int* a1, int* a2) { return call<void>(id::GET_VEHICLE_COLOURS, a0, a1, a2); }
inline int GET_VEHICLE_CURRENT_DRIVE_GEAR(int a0) { return call<int>(id::GET_VEHICLE_CURRENT_DRIVE_GEAR, a0); }
inline float GET_VEHICLE_DIRT_LEVEL(int a0) { return call<float>(id::GET_VEHICLE_DIRT_LEVEL, a0); }
inline float GET_VEHICLE_DOOR_ANGLE_RATIO(int a0, int a1) { return call<float>(id::GET_VEHICLE_DOOR_ANGLE_RATIO, a0, a1); }
inline float GET_VEHICLE_ENGINE_HEALTH(int a0) { return call<float>(id::GET_VEHICLE_ENGINE_HEALTH, a0); }
inline int GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(int a0) { return call<int>(id::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS, a0); }
inline int GET_VEHICLE_MOD(int a0, int a1) { return call<int>(id::GET_VEHICLE_MOD, a0, a1); }
inline int GET_VEHICLE_PED_IS_IN(int a0, bool a1) { return call<int>(id::GET_VEHICLE_PED_IS_IN, a0, a1); }
inline void GET_VEHICLE_TYRE_SMOKE_COLOR(int a0, int* a1, int* a2, int* a3) { return call<void>(id::GET_VEHICLE_TYRE_SMOKE_COLOR, a0, a1, a2, a3); }
inline int GET_VEHICLE_WINDOW_TINT(int a0) { return call<int>(id::GET_VEHICLE_WINDOW_TINT, a0); }
inline bool GET_WATER_HEIGHT(float a0, float a1, float a2, float* a3) { return call<bool>(id::GET_WATER_HEIGHT, a0, a1, a2, a3); }
inline int GET_WAYPOINT_BLIP_ENUM_ID() { return call<int>(id::GET_WAYPOINT_BLIP_ENUM_ID); }
inline unsigned GET_WEAPONTYPE_MODEL(unsigned a0) { return call<unsigned>(id::GET_WEAPONTYPE_MODEL, a0); }
inline unsigned GET_WEAPON_COMPONENT_TYPE_MODEL(unsigned a0) { return call<unsigned>(id::GET_WEAPON_COMPONENT_TYPE_MODEL, a0); }
inline void GIVE_PED_HELMET(int a0, bool a1, int a2, int a3) { return call<void>(id::GIVE_PED_HELMET, a0, a1, a2, a3); }
inline void GIVE_WEAPON_COMPONENT_TO_PED(int a0, unsigned a1, unsigned a2) { return call<void>(id::GIVE_WEAPON_COMPONENT_TO_PED, a0, a1, a2); }
inline void GIVE_WEAPON_TO_PED(int a0, unsigned a1, int a2, bool a3, bool a4) { return call<void>(id::GIVE_WEAPON_TO_PED, a0, a1, a2, a3, a4); }
inline bool HAS_ANIM_DICT_LOADED(const char* a0) { return call<bool>(id::HAS_ANIM_DICT_LOADED, a0); }
inline bool HAS_ANIM_SET_LOADED(const char* a0) { return call<bool>(id::HAS_ANIM_SET_LOADED, a0); }
inline bool HAS_CLIP_SET_LOADED(const char* a0) { return call<bool>(id::HAS_CLIP_SET_LOADED, a0); }
inline bool HAS_COLLISION_LOADED_AROUND_ENTITY(int a0) { return call<bool>(id::HAS_COLLISION_LOADED_AROUND_ENTITY, a0); }
inline bool HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(int a0, int a1, bool a2) { return call<bool>(id::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY, a0, a1, a2); }
inline bool HAS_ENTITY_CLEAR_LOS_TO_ENTITY(int a0, int a1, int a2) { return call<bool>(id::HAS_ENTITY_CLEAR_LOS_TO_ENTITY, a0, a1, a2); }
inline bool HAS_ENTITY_COLLIDED_WITH_ANYTHING(int a0) { return call<bool>(id::HAS_ENTITY_COLLIDED_WITH_ANYTHING, a0); }
inline bool HAS_MODEL_LOADED(unsigned a0) { return call<bool>(id::HAS_MODEL_LOADED, a0); }
inline bool HAS_PED_GOT_WEAPON(int a0, unsigned a1, bool a2) { return call<bool>(id::HAS_PED_GOT_WEAPON, a0, a1, a2); }
inline bool HAS_STREAMED_TEXTURE_DICT_LOADED(const char* a0) { return call<bool>(id::HAS_STREAMED_TEXTURE_DICT_LOADED, a0); }
inline bool HAS_WEAPON_ASSET_LOADED(unsigned a0) { return call<bool>(id::HAS_WEAPON_ASSET_LOADED, a0); }
inline void HIDE_HUD_AND_RADAR_THIS_FRAME() { return call<void>(id::HIDE_HUD_AND_RADAR_THIS_FRAME); }
inline void HIDE_HUD_COMPONENT_THIS_FRAME(int a0) { return call<void>(id::HIDE_HUD_COMPONENT_THIS_FRAME, a0); }
inline bool IS_ANY_SPEECH_PLAYING(int a0) { return call<bool>(id::IS_ANY_SPEECH_PLAYING, a0); }
inline bool IS_CONTROL_PRESSED(int a0, int a1) { return call<bool>(id::IS_CONTROL_PRESSED, a0, a1); }
inline bool IS_CUTSCENE_PLAYING() { return call<bool>(id::IS_CUTSCENE_PLAYING); }
inline bool IS_DISABLED_CONTROL_PRESSED(int a0, int a1) { return call<bool>(id::IS_DISABLED_CONTROL_PRESSED, a0, a1); }
inline bool IS_ENTITY_A_MISSION_ENTITY(int a0) { return call<bool>(id::IS_ENTITY_A_MISSION_ENTITY, a0); }
inline bool IS_ENTITY_A_PED(int a0) { return call<bool>(id::IS_ENTITY_A_PED, a0); }
inline bool IS_ENTITY_DEAD(int a0, bool a1) { return call<bool>(id::IS_ENTITY_DEAD, a0, a1); }
inline bool IS_ENTITY_IN_AIR(int a0) { return call<bool>(id::IS_ENTITY_IN_AIR, a0); }
inline bool IS_ENTITY_IN_WATER(int a0) { return call<bool>(id::IS_ENTITY_IN_WATER, a0); }
inline bool IS_ENTITY_ON_SCREEN(int a0) { return call<bool>(id::IS_ENTITY_ON_SCREEN, a0); }
inline bool IS_ENTITY_PLAYING_ANIM(int a0, const char* a1, const char* a2, int a3) { return call<bool>(id::IS_ENTITY_PLAYING_ANIM, a0, a1, a2, a3); }
inline bool IS_ENTITY_TOUCHING_ENTITY(int a0, int a1) { return call<bool>(id::IS_ENTITY_TOUCHING_ENTITY, a0, a1); }
inline bool IS_EXPLOSION_IN_SPHERE(int a0, float a1, float a2, float a3, float a4) { return call<bool>(id::IS_EXPLOSION_IN_SPHERE, a0, a1, a2, a3, a4); }
inline bool IS_GAMEPLAY_HINT_ACTIVE() { return call<bool>(id::IS_GAMEPLAY_HINT_ACTIVE); }
inline bool IS_HELP_MESSAGE_BEING_DISPLAYED() { return call<bool>(id::IS_HELP_MESSAGE_BEING_DISPLAYED); }
inline bool IS_MINIGAME_IN_PROGRESS() { return call<bool>(id::IS_MINIGAME_IN_PROGRESS); }
inline bool IS_MODEL_A_VEHICLE(unsigned a0) { return call<bool>(id::IS_MODEL_A_VEHICLE, a0); }
inline bool IS_MODEL_IN_CDIMAGE(unsigned a0) { return call<bool>(id::IS_MODEL_IN_CDIMAGE, a0); }
inline bool IS_MODEL_VALID(unsigned a0) { return call<bool>(id::IS_MODEL_VALID, a0); }
inline bool IS_PAUSE_MENU_ACTIVE() { return call<bool>(id::IS_PAUSE_MENU_ACTIVE); }
inline bool IS_PED_ARMED(int a0, int a1) { return call<bool>(id::IS_PED_ARMED, a0, a1); }
inline bool IS_PED_BEING_STUNNED(int a0, int a1) { return call<bool>(id::IS_PED_BEING_STUNNED, a0, a1); }
inline bool IS_PED_COMPONENT_VARIATION_VALID(int a0, int a1, int a2, int a3) { return call<bool>(id::IS_PED_COMPONENT_VARIATION_VALID, a0, a1, a2, a3); }
inline bool IS_PED_DEAD_OR_DYING(int a0, bool a1) { return call<bool>(id::IS_PED_DEAD_OR_DYING, a0, a1); }
inline bool IS_PED_FALLING(int a0) { return call<bool>(id::IS_PED_FALLING, a0); }
inline bool IS_PED_FLEEING(int a0) { return call<bool>(id::IS_PED_FLEEING, a0); }
inline bool IS_PED_HUMAN(int a0) { return call<bool>(id::IS_PED_HUMAN, a0); }
inline bool IS_PED_IN_ANY_HELI(int a0) { return call<bool>(id::IS_PED_IN_ANY_HELI, a0); }
inline bool IS_PED_IN_ANY_PLANE(int a0) { return call<bool>(id::IS_PED_IN_ANY_PLANE, a0); }
inline bool IS_PED_IN_ANY_VEHICLE(int a0, bool a1) { return call<bool>(id::IS_PED_IN_ANY_VEHICLE, a0, a1); }
inline bool IS_PED_IN_COMBAT(int a0, int a1) { return call<bool>(id::IS_PED_IN_COMBAT, a0, a1); }
inline bool IS_PED_IN_MELEE_COMBAT(int a0) { return call<bool>(id::IS_PED_IN_MELEE_COMBAT, a0); }
inline bool IS_PED_IN_VEHICLE(int a0, int a1, bool a2) { return call<bool>(id::IS_PED_IN_VEHICLE, a0, a1, a2); }
inline bool IS_PED_JUMPING(int a0) { return call<bool>(id::IS_PED_JUMPING, a0); }
inline bool IS_PED_MALE(int a0) { return call<bool>(id::IS_PED_MALE, a0); }
inline bool IS_PED_ON_FOOT(int a0) { return call<bool>(id::IS_PED_ON_FOOT, a0); }
inline bool IS_PED_PERFORMING_MELEE_ACTION(int a0) { return call<bool>(id::IS_PED_PERFORMING_MELEE_ACTION, a0); }
inline bool IS_PED_RAGDOLL(int a0) { return call<bool>(id::IS_PED_RAGDOLL, a0); }
inline bool IS_PED_RUNNING(int a0) { return call<bool>(id::IS_PED_RUNNING, a0); }
inline bool IS_PED_RUNNING_MOBILE_PHONE_TASK(int a0) { return call<bool>(id::IS_PED_RUNNING_MOBILE_PHONE_TASK, a0); }
inline bool IS_PED_SHOOTING(int a0) { return call<bool>(id::IS_PED_SHOOTING, a0); }
inline bool IS_PED_SITTING_IN_VEHICLE(int a0, int a1) { return call<bool>(id::IS_PED_SITTING_IN_VEHICLE, a0, a1); }
inline bool IS_PED_SPRINTING(int a0) { return call<bool>(id::IS_PED_SPRINTING, a0); }
inline bool IS_PED_STILL(int a0) { return call<bool>(id::IS_PED_STILL, a0); }
inline bool IS_PED_SWIMMING(int a0) { return call<bool>(id::IS_PED_SWIMMING, a0); }
inline bool IS_PED_USING_ANY_SCENARIO(int a0) { return call<bool>(id::IS_PED_USING_ANY_SCENARIO, a0); }
inline bool IS_PED_WEARING_HELMET(int a0) { return call<bool>(id::IS_PED_WEARING_HELMET, a0); }
inline bool IS_PLAYER_BEING_ARRESTED(int a0, bool a1) { return call<bool>(id::IS_PLAYER_BEING_ARRESTED, a0, a1); }
inline bool IS_PLAYER_CONTROL_ON(int a0) { return call<bool>(id::IS_PLAYER_CONTROL_ON, a0); }
inline bool IS_PLAYER_DEAD(int a0) { return call<bool>(id::IS_PLAYER_DEAD, a0); }
inline bool IS_PLAYER_FREE_AIMING(int a0) { return call<bool>(id::IS_PLAYER_FREE_AIMING, a0); }
inline bool IS_PLAYER_FREE_AIMING_AT_ENTITY(int a0, int a1) { return call<bool>(id::IS_PLAYER_FREE_AIMING_AT_ENTITY, a0, a1); }
inline bool IS_PLAYER_PLAYING(int a0) { return call<bool>(id::IS_PLAYER_PLAYING, a0); }
inline bool IS_PLAYER_SWITCH_IN_PROGRESS() { return call<bool>(id::IS_PLAYER_SWITCH_IN_PROGRESS); }
inline bool IS_SCREEN_FADED_OUT() { return call<bool>(id::IS_SCREEN_FADED_OUT); }
inline bool IS_SPHERE_VISIBLE(float a0, float a1, float a2, float a3) { return call<bool>(id::IS_SPHERE_VISIBLE, a0, a1, a2, a3); }
inline bool IS_THIS_MODEL_A_BICYCLE(unsigned a0) { return call<bool>(id::IS_THIS_MODEL_A_BICYCLE, a0); }
inline bool IS_THIS_MODEL_A_BIKE(unsigned a0) { return call<bool>(id::IS_THIS_MODEL_A_BIKE, a0); }
inline bool IS_THIS_MODEL_A_CAR(unsigned a0) { return call<bool>(id::IS_THIS_MODEL_A_CAR, a0); }
inline bool IS_THIS_MODEL_A_HELI(unsigned a0) { return call<bool>(id::IS_THIS_MODEL_A_HELI, a0); }
inline bool IS_TOGGLE_MOD_ON(int a0, int a1) { return call<bool>(id::IS_TOGGLE_MOD_ON, a0, a1); }
inline bool IS_USING_KEYBOARD_AND_MOUSE(int a0) { return call<bool>(id::IS_USING_KEYBOARD_AND_MOUSE, a0); }
inline bool IS_VEHICLE_A_CONVERTIBLE(int a0, bool a1) { return call<bool>(id::IS_VEHICLE_A_CONVERTIBLE, a0, a1); }
inline bool IS_VEHICLE_DRIVEABLE(int a0, bool a1) { return call<bool>(id::IS_VEHICLE_DRIVEABLE, a0, a1); }
inline bool IS_VEHICLE_ON_ALL_WHEELS(int a0) { return call<bool>(id::IS_VEHICLE_ON_ALL_WHEELS, a0); }
inline bool IS_VEHICLE_SEAT_FREE(int a0, int a1, bool a2) { return call<bool>(id::IS_VEHICLE_SEAT_FREE, a0, a1, a2); }
inline bool IS_VEHICLE_SIREN_ON(int a0) { return call<bool>(id::IS_VEHICLE_SIREN_ON, a0); }
inline bool IS_VEHICLE_TYRE_BURST(int a0, int a1, bool a2) { return call<bool>(id::IS_VEHICLE_TYRE_BURST, a0, a1, a2); }
inline bool IS_WAYPOINT_ACTIVE() { return call<bool>(id::IS_WAYPOINT_ACTIVE); }
inline bool IS_WEAPON_VALID(unsigned a0) { return call<bool>(id::IS_WEAPON_VALID, a0); }
inline void LOAD_CLOUD_HAT(const char* a0, float a1) { return call<void>(id::LOAD_CLOUD_HAT, a0, a1); }
inline void LOWER_CONVERTIBLE_ROOF(int a0, bool a1) { return call<void>(id::LOWER_CONVERTIBLE_ROOF, a0, a1); }
inline void MODIFY_VEHICLE_TOP_SPEED(int a0, float a1) { return call<void>(id::MODIFY_VEHICLE_TOP_SPEED, a0, a1); }
inline void MODIFY_WATER(float a0, float a1, float a2, float a3) { return call<void>(id::MODIFY_WATER, a0, a1, a2, a3); }
inline void OVERRIDE_LODSCALE_THIS_FRAME(float a0) { return call<void>(id::OVERRIDE_LODSCALE_THIS_FRAME, a0); }
inline void PAUSE_CLOCK(bool a0) { return call<void>(id::PAUSE_CLOCK, a0); }
inline bool PLACE_OBJECT_ON_GROUND_PROPERLY(int a0) { return call<bool>(id::PLACE_OBJECT_ON_GROUND_PROPERLY, a0); }
inline int PLAYER_ID() { return call<int>(id::PLAYER_ID); }
inline int PLAYER_PED_ID() { return call<int>(id::PLAYER_PED_ID); }
inline void PLAY_PED_AMBIENT_SPEECH_NATIVE(int a0, const char* a1, const char* a2, int a3) { return call<void>(id::PLAY_PED_AMBIENT_SPEECH_NATIVE, a0, a1, a2, a3); }
inline void PLAY_SOUND_FRONTEND(int a0, const char* a1, const char* a2, bool a3) { return call<void>(id::PLAY_SOUND_FRONTEND, a0, a1, a2, a3); }
inline void RAISE_CONVERTIBLE_ROOF(int a0, bool a1) { return call<void>(id::RAISE_CONVERTIBLE_ROOF, a0, a1); }
inline void REMOVE_ALL_PED_WEAPONS(int a0, bool a1) { return call<void>(id::REMOVE_ALL_PED_WEAPONS, a0, a1); }
inline void REMOVE_BLIP(int* a0) { return call<void>(id::REMOVE_BLIP, a0); }
inline void REMOVE_MODEL_HIDE(float a0, float a1, float a2, float a3, unsigned a4, bool a5) { return call<void>(id::REMOVE_MODEL_HIDE, a0, a1, a2, a3, a4, a5); }
inline void REMOVE_PED_FROM_GROUP(int a0) { return call<void>(id::REMOVE_PED_FROM_GROUP, a0); }
inline void REMOVE_PED_HELMET(int a0, bool a1) { return call<void>(id::REMOVE_PED_HELMET, a0, a1); }
inline void REMOVE_SCRIPT_FIRE(int a0) { return call<void>(id::REMOVE_SCRIPT_FIRE, a0); }
inline void REMOVE_WEAPON_FROM_PED(int a0, unsigned a1) { return call<void>(id::REMOVE_WEAPON_FROM_PED, a0, a1); }
inline void RENDER_SCRIPT_CAMS(bool a0, bool a1, int a2, bool a3, bool a4, int a5) { return call<void>(id::RENDER_SCRIPT_CAMS, a0, a1, a2, a3, a4, a5); }
inline void REQUEST_ANIM_DICT(const char* a0) { return call<void>(id::REQUEST_ANIM_DICT, a0); }
inline void REQUEST_ANIM_SET(const char* a0) { return call<void>(id::REQUEST_ANIM_SET, a0); }
inline void REQUEST_CLIP_SET(const char* a0) { return call<void>(id::REQUEST_CLIP_SET, a0); }
inline void REQUEST_COLLISION_AT_COORD(float a0, float a1, float a2) { return call<void>(id::REQUEST_COLLISION_AT_COORD, a0, a1, a2); }
inline void REQUEST_MODEL(unsigned a0) { return call<void>(id::REQUEST_MODEL, a0); }
inline void REQUEST_STREAMED_TEXTURE_DICT(const char* a0, bool a1) { return call<void>(id::REQUEST_STREAMED_TEXTURE_DICT, a0, a1); }
inline void REQUEST_WEAPON_ASSET(unsigned a0, int a1, int a2) { return call<void>(id::REQUEST_WEAPON_ASSET, a0, a1, a2); }
inline void RESET_PED_MOVEMENT_CLIPSET(int a0, float a1) { return call<void>(id::RESET_PED_MOVEMENT_CLIPSET, a0, a1); }
inline void RESET_PED_STRAFE_CLIPSET(int a0) { return call<void>(id::RESET_PED_STRAFE_CLIPSET, a0); }
inline void RESET_PLAYER_STAMINA(int a0) { return call<void>(id::RESET_PLAYER_STAMINA, a0); }
inline void SET_BIGMAP_ACTIVE(bool a0, bool a1) { return call<void>(id::SET_BIGMAP_ACTIVE, a0, a1); }
inline void SET_BLIP_ALPHA(int a0, int a1) { return call<void>(id::SET_BLIP_ALPHA, a0, a1); }
inline void SET_BLIP_AS_SHORT_RANGE(int a0, bool a1) { return call<void>(id::SET_BLIP_AS_SHORT_RANGE, a0, a1); }
inline void SET_BLIP_COLOUR(int a0, int a1) { return call<void>(id::SET_BLIP_COLOUR, a0, a1); }
inline void SET_BLIP_COORDS(int a0, float a1, float a2, float a3) { return call<void>(id::SET_BLIP_COORDS, a0, a1, a2, a3); }
inline void SET_BLIP_FLASHES(int a0, bool a1) { return call<void>(id::SET_BLIP_FLASHES, a0, a1); }
inline void SET_BLIP_ROUTE(int a0, bool a1) { return call<void>(id::SET_BLIP_ROUTE, a0, a1); }
inline void SET_BLIP_ROUTE_COLOUR(int a0, int a1) { return call<void>(id::SET_BLIP_ROUTE_COLOUR, a0, a1); }
inline void SET_BLIP_SPRITE(int a0, int a1) { return call<void>(id::SET_BLIP_SPRITE, a0, a1); }
inline void SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(int a0, bool a1) { return call<void>(id::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, a0, a1); }
inline void SET_CAM_ACTIVE(int a0, bool a1) { return call<void>(id::SET_CAM_ACTIVE, a0, a1); }
inline void SET_CAM_COORD(int a0, float a1, float a2, float a3) { return call<void>(id::SET_CAM_COORD, a0, a1, a2, a3); }
inline void SET_CAM_DOF_STRENGTH(int a0, float a1) { return call<void>(id::SET_CAM_DOF_STRENGTH, a0, a1); }
inline void SET_CAM_FAR_DOF(int a0, float a1) { return call<void>(id::SET_CAM_FAR_DOF, a0, a1); }
inline void SET_CAM_FOV(int a0, float a1) { return call<void>(id::SET_CAM_FOV, a0, a1); }
inline void SET_CAM_NEAR_DOF(int a0, float a1) { return call<void>(id::SET_CAM_NEAR_DOF, a0, a1); }
inline void SET_CAM_ROT(int a0, float a1, float a2, float a3, int a4) { return call<void>(id::SET_CAM_ROT, a0, a1, a2, a3, a4); }
inline void SET_CLOCK_TIME(int a0, int a1, int a2) { return call<void>(id::SET_CLOCK_TIME, a0, a1, a2); }
inline void SET_CURRENT_PED_WEAPON(int a0, unsigned a1, bool a2) { return call<void>(id::SET_CURRENT_PED_WEAPON, a0, a1, a2); }
inline void SET_DRIVER_ABILITY(int a0, float a1) { return call<void>(id::SET_DRIVER_ABILITY, a0, a1); }
inline void SET_DRIVER_AGGRESSIVENESS(int a0, float a1) { return call<void>(id::SET_DRIVER_AGGRESSIVENESS, a0, a1); }
inline void SET_DRIVE_TASK_CRUISE_SPEED(int a0, float a1) { return call<void>(id::SET_DRIVE_TASK_CRUISE_SPEED, a0, a1); }
inline void SET_ENTITY_AS_MISSION_ENTITY(int a0, bool a1, bool a2) { return call<void>(id::SET_ENTITY_AS_MISSION_ENTITY, a0, a1, a2); }
inline void SET_ENTITY_AS_NO_LONGER_NEEDED(int* a0) { return call<void>(id::SET_ENTITY_AS_NO_LONGER_NEEDED, a0); }
inline void SET_ENTITY_COLLISION(int a0, bool a1, bool a2) { return call<void>(id::SET_ENTITY_COLLISION, a0, a1, a2); }
inline void SET_ENTITY_COORDS(int a0, float a1, float a2, float a3, bool a4, bool a5, bool a6, bool a7) { return call<void>(id::SET_ENTITY_COORDS, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void SET_ENTITY_COORDS_NO_OFFSET(int a0, float a1, float a2, float a3, bool a4, bool a5, bool a6) { return call<void>(id::SET_ENTITY_COORDS_NO_OFFSET, a0, a1, a2, a3, a4, a5, a6); }
inline void SET_ENTITY_HEADING(int a0, float a1) { return call<void>(id::SET_ENTITY_HEADING, a0, a1); }
inline void SET_ENTITY_HEALTH(int a0, int a1, int a2, unsigned a3) { return call<void>(id::SET_ENTITY_HEALTH, a0, a1, a2, a3); }
inline void SET_ENTITY_INVINCIBLE(int a0, bool a1, bool a2) { return call<void>(id::SET_ENTITY_INVINCIBLE, a0, a1, a2); }
inline void SET_ENTITY_MAX_SPEED(int a0, float a1) { return call<void>(id::SET_ENTITY_MAX_SPEED, a0, a1); }
inline void SET_ENTITY_NO_COLLISION_ENTITY(int a0, int a1, bool a2) { return call<void>(id::SET_ENTITY_NO_COLLISION_ENTITY, a0, a1, a2); }
inline void SET_ENTITY_PROOFS(int a0, bool a1, bool a2, bool a3, bool a4, bool a5, bool a6, bool a7, bool a8) { return call<void>(id::SET_ENTITY_PROOFS, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void SET_ENTITY_ROTATION(int a0, float a1, float a2, float a3, int a4, bool a5) { return call<void>(id::SET_ENTITY_ROTATION, a0, a1, a2, a3, a4, a5); }
inline void SET_ENTITY_VELOCITY(int a0, float a1, float a2, float a3) { return call<void>(id::SET_ENTITY_VELOCITY, a0, a1, a2, a3); }
inline void SET_ENTITY_VISIBLE(int a0, bool a1, bool a2) { return call<void>(id::SET_ENTITY_VISIBLE, a0, a1, a2); }
inline void SET_EVERYONE_IGNORE_PLAYER(int a0, bool a1) { return call<void>(id::SET_EVERYONE_IGNORE_PLAYER, a0, a1); }
inline void SET_EXPLOSIVE_AMMO_THIS_FRAME(int a0) { return call<void>(id::SET_EXPLOSIVE_AMMO_THIS_FRAME, a0); }
inline void SET_EXPLOSIVE_MELEE_THIS_FRAME(int a0) { return call<void>(id::SET_EXPLOSIVE_MELEE_THIS_FRAME, a0); }
inline void SET_FIRE_AMMO_THIS_FRAME(int a0) { return call<void>(id::SET_FIRE_AMMO_THIS_FRAME, a0); }
inline void SET_FOCUS_POS_AND_VEL(float a0, float a1, float a2, float a3, float a4, float a5) { return call<void>(id::SET_FOCUS_POS_AND_VEL, a0, a1, a2, a3, a4, a5); }
inline void SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE(float a0) { return call<void>(id::SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE, a0); }
inline void SET_GAMEPLAY_ENTITY_HINT(int a0, float a1, float a2, float a3, bool a4, int a5, int a6, int a7, int a8) { return call<void>(id::SET_GAMEPLAY_ENTITY_HINT, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void SET_GAMEPLAY_HINT_CAMERA_RELATIVE_SIDE_OFFSET(float a0) { return call<void>(id::SET_GAMEPLAY_HINT_CAMERA_RELATIVE_SIDE_OFFSET, a0); }
inline void SET_GAMEPLAY_HINT_CAMERA_RELATIVE_VERTICAL_OFFSET(float a0) { return call<void>(id::SET_GAMEPLAY_HINT_CAMERA_RELATIVE_VERTICAL_OFFSET, a0); }
inline void SET_GAMEPLAY_HINT_FOLLOW_DISTANCE_SCALAR(float a0) { return call<void>(id::SET_GAMEPLAY_HINT_FOLLOW_DISTANCE_SCALAR, a0); }
inline void SET_GAMEPLAY_HINT_FOV(float a0) { return call<void>(id::SET_GAMEPLAY_HINT_FOV, a0); }
inline void SET_GRAVITY_LEVEL(int a0) { return call<void>(id::SET_GRAVITY_LEVEL, a0); }
inline void SET_GROUP_SEPARATION_RANGE(int a0, float a1) { return call<void>(id::SET_GROUP_SEPARATION_RANGE, a0, a1); }
inline void SET_HELI_BLADES_FULL_SPEED(int a0) { return call<void>(id::SET_HELI_BLADES_FULL_SPEED, a0); }
inline void SET_MAX_WANTED_LEVEL(int a0) { return call<void>(id::SET_MAX_WANTED_LEVEL, a0); }
inline void SET_MOBILE_PHONE_RADIO_STATE(bool a0) { return call<void>(id::SET_MOBILE_PHONE_RADIO_STATE, a0); }
inline void SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY(bool a0) { return call<void>(id::SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY, a0); }
inline void SET_MODEL_AS_NO_LONGER_NEEDED(unsigned a0) { return call<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, a0); }
inline void SET_NITROUS_IS_ACTIVE(int a0, bool a1) { return call<void>(id::SET_NITROUS_IS_ACTIVE, a0, a1); }
inline void SET_NITROUS_IS_VISIBLE(int a0, bool a1) { return call<void>(id::SET_NITROUS_IS_VISIBLE, a0, a1); }
inline void SET_OVERRIDE_TRACTION_LOSS_MULTIPLIER(int a0, float a1) { return call<void>(id::SET_OVERRIDE_TRACTION_LOSS_MULTIPLIER, a0, a1); }
inline void SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { return call<void>(id::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, a0); }
inline void SET_PED_ACCURACY(int a0, int a1) { return call<void>(id::SET_PED_ACCURACY, a0, a1); }
inline void SET_PED_ALERTNESS(int a0, int a1) { return call<void>(id::SET_PED_ALERTNESS, a0, a1); }
inline void SET_PED_ARMOUR(int a0, int a1) { return call<void>(id::SET_PED_ARMOUR, a0, a1); }
inline void SET_PED_AS_GROUP_MEMBER(int a0, int a1) { return call<void>(id::SET_PED_AS_GROUP_MEMBER, a0, a1); }
inline void SET_PED_AS_NO_LONGER_NEEDED(int* a0) { return call<void>(id::SET_PED_AS_NO_LONGER_NEEDED, a0); }
inline void SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(int a0, int a1) { return call<void>(id::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, a0, a1); }
inline void SET_PED_CAN_RAGDOLL(int a0, bool a1) { return call<void>(id::SET_PED_CAN_RAGDOLL, a0, a1); }
inline void SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(int a0, int a1, bool a2) { return call<void>(id::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER, a0, a1, a2); }
inline void SET_PED_COMBAT_ABILITY(int a0, int a1) { return call<void>(id::SET_PED_COMBAT_ABILITY, a0, a1); }
inline void SET_PED_COMBAT_ATTRIBUTES(int a0, int a1, bool a2) { return call<void>(id::SET_PED_COMBAT_ATTRIBUTES, a0, a1, a2); }
inline void SET_PED_COMBAT_MOVEMENT(int a0, int a1) { return call<void>(id::SET_PED_COMBAT_MOVEMENT, a0, a1); }
inline void SET_PED_COMPONENT_VARIATION(int a0, int a1, int a2, int a3, int a4) { return call<void>(id::SET_PED_COMPONENT_VARIATION, a0, a1, a2, a3, a4); }
inline void SET_PED_CONFIG_FLAG(int a0, int a1, bool a2) { return call<void>(id::SET_PED_CONFIG_FLAG, a0, a1, a2); }
inline void SET_PED_DEFAULT_COMPONENT_VARIATION(int a0) { return call<void>(id::SET_PED_DEFAULT_COMPONENT_VARIATION, a0); }
inline void SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { return call<void>(id::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME, a0); }
inline void SET_PED_DIES_WHEN_INJURED(int a0, bool a1) { return call<void>(id::SET_PED_DIES_WHEN_INJURED, a0, a1); }
inline void SET_PED_FLEE_ATTRIBUTES(int a0, int a1, bool a2) { return call<void>(id::SET_PED_FLEE_ATTRIBUTES, a0, a1, a2); }
inline void SET_PED_INFINITE_AMMO_CLIP(int a0, bool a1) { return call<void>(id::SET_PED_INFINITE_AMMO_CLIP, a0, a1); }
inline void SET_PED_INTO_VEHICLE(int a0, int a1, int a2) { return call<void>(id::SET_PED_INTO_VEHICLE, a0, a1, a2); }
inline void SET_PED_KEEP_TASK(int a0, bool a1) { return call<void>(id::SET_PED_KEEP_TASK, a0, a1); }
inline void SET_PED_MAX_HEALTH(int a0, int a1) { return call<void>(id::SET_PED_MAX_HEALTH, a0, a1); }
inline void SET_PED_MOVEMENT_CLIPSET(int a0, const char* a1, float a2) { return call<void>(id::SET_PED_MOVEMENT_CLIPSET, a0, a1, a2); }
inline void SET_PED_MOVE_RATE_OVERRIDE(int a0, float a1) { return call<void>(id::SET_PED_MOVE_RATE_OVERRIDE, a0, a1); }
inline void SET_PED_NEVER_LEAVES_GROUP(int a0, bool a1) { return call<void>(id::SET_PED_NEVER_LEAVES_GROUP, a0, a1); }
inline void SET_PED_PROP_INDEX(int a0, int a1, int a2, int a3, bool a4, int a5) { return call<void>(id::SET_PED_PROP_INDEX, a0, a1, a2, a3, a4, a5); }
inline void SET_PED_RANDOM_COMPONENT_VARIATION(int a0, int a1) { return call<void>(id::SET_PED_RANDOM_COMPONENT_VARIATION, a0, a1); }
inline void SET_PED_RELATIONSHIP_GROUP_HASH(int a0, unsigned a1) { return call<void>(id::SET_PED_RELATIONSHIP_GROUP_HASH, a0, a1); }
inline void SET_PED_STRAFE_CLIPSET(int a0, const char* a1) { return call<void>(id::SET_PED_STRAFE_CLIPSET, a0, a1); }
inline void SET_PED_SUFFERS_CRITICAL_HITS(int a0, bool a1) { return call<void>(id::SET_PED_SUFFERS_CRITICAL_HITS, a0, a1); }
inline void SET_PED_SWEAT(int a0, float a1) { return call<void>(id::SET_PED_SWEAT, a0, a1); }
inline bool SET_PED_TO_RAGDOLL(int a0, int a1, int a2, int a3, bool a4, bool a5, bool a6) { return call<bool>(id::SET_PED_TO_RAGDOLL, a0, a1, a2, a3, a4, a5, a6); }
inline void SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(int a0, float a1) { return call<void>(id::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER, a0, a1); }
inline void SET_PLAYER_INVINCIBLE(int a0, bool a1) { return call<void>(id::SET_PLAYER_INVINCIBLE, a0, a1); }
inline void SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(int a0, float a1, bool a2) { return call<void>(id::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER, a0, a1, a2); }
inline void SET_PLAYER_MELEE_WEAPON_DEFENSE_MODIFIER(int a0, float a1) { return call<void>(id::SET_PLAYER_MELEE_WEAPON_DEFENSE_MODIFIER, a0, a1); }
inline void SET_PLAYER_MODEL(int a0, unsigned a1) { return call<void>(id::SET_PLAYER_MODEL, a0, a1); }
inline void SET_PLAYER_NOISE_MULTIPLIER(int a0, float a1) { return call<void>(id::SET_PLAYER_NOISE_MULTIPLIER, a0, a1); }
inline void SET_PLAYER_WANTED_CENTRE_POSITION(int a0, float a1, float a2, float a3) { return call<void>(id::SET_PLAYER_WANTED_CENTRE_POSITION, a0, a1, a2, a3); }
inline void SET_PLAYER_WANTED_LEVEL(int a0, int a1, bool a2) { return call<void>(id::SET_PLAYER_WANTED_LEVEL, a0, a1, a2); }
inline void SET_PLAYER_WANTED_LEVEL_NOW(int a0, bool a1) { return call<void>(id::SET_PLAYER_WANTED_LEVEL_NOW, a0, a1); }
inline void SET_PLAYER_WEAPON_DAMAGE_MODIFIER(int a0, float a1) { return call<void>(id::SET_PLAYER_WEAPON_DAMAGE_MODIFIER, a0, a1); }
inline void SET_PLAYER_WEAPON_DEFENSE_MODIFIER(int a0, float a1) { return call<void>(id::SET_PLAYER_WEAPON_DEFENSE_MODIFIER, a0, a1); }
inline void SET_POLICE_IGNORE_PLAYER(int a0, bool a1) { return call<void>(id::SET_POLICE_IGNORE_PLAYER, a0, a1); }
inline void SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { return call<void>(id::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, a0); }
inline void SET_RELATIONSHIP_BETWEEN_GROUPS(int a0, unsigned a1, unsigned a2) { return call<void>(id::SET_RELATIONSHIP_BETWEEN_GROUPS, a0, a1, a2); }
inline void SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(int a0, float a1) { return call<void>(id::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER, a0, a1); }
inline void SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(float a0, float a1) { return call<void>(id::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME, a0, a1); }
inline void SET_SEETHROUGH(bool a0) { return call<void>(id::SET_SEETHROUGH, a0); }
inline void SET_SUPER_JUMP_THIS_FRAME(int a0) { return call<void>(id::SET_SUPER_JUMP_THIS_FRAME, a0); }
inline void SET_SWIM_MULTIPLIER_FOR_PLAYER(int a0, float a1) { return call<void>(id::SET_SWIM_MULTIPLIER_FOR_PLAYER, a0, a1); }
inline void SET_TEXT_CENTRE(bool a0) { return call<void>(id::SET_TEXT_CENTRE, a0); }
inline void SET_TEXT_COLOUR(int a0, int a1, int a2, int a3) { return call<void>(id::SET_TEXT_COLOUR, a0, a1, a2, a3); }
inline void SET_TEXT_DROPSHADOW(int a0, int a1, int a2, int a3, int a4) { return call<void>(id::SET_TEXT_DROPSHADOW, a0, a1, a2, a3, a4); }
inline void SET_TEXT_FONT(int a0) { return call<void>(id::SET_TEXT_FONT, a0); }
inline void SET_TEXT_RIGHT_JUSTIFY(bool a0) { return call<void>(id::SET_TEXT_RIGHT_JUSTIFY, a0); }
inline void SET_TEXT_SCALE(float a0, float a1) { return call<void>(id::SET_TEXT_SCALE, a0, a1); }
inline void SET_TEXT_WRAP(float a0, float a1) { return call<void>(id::SET_TEXT_WRAP, a0, a1); }
inline void SET_TIMECYCLE_MODIFIER(const char* a0) { return call<void>(id::SET_TIMECYCLE_MODIFIER, a0); }
inline void SET_TIMECYCLE_MODIFIER_STRENGTH(float a0) { return call<void>(id::SET_TIMECYCLE_MODIFIER_STRENGTH, a0); }
inline void SET_TIME_SCALE(float a0) { return call<void>(id::SET_TIME_SCALE, a0); }
inline void SET_USE_HI_DOF() { return call<void>(id::SET_USE_HI_DOF); }
inline void SET_VEHICLE_ALARM(int a0, bool a1) { return call<void>(id::SET_VEHICLE_ALARM, a0, a1); }
inline void SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(int a0, bool a1) { return call<void>(id::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED, a0, a1); }
inline void SET_VEHICLE_COLOURS(int a0, int a1, int a2) { return call<void>(id::SET_VEHICLE_COLOURS, a0, a1, a2); }
inline void SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(int a0, int a1, int a2, int a3) { return call<void>(id::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR, a0, a1, a2, a3); }
inline void SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(int a0, int a1, int a2, int a3) { return call<void>(id::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR, a0, a1, a2, a3); }
inline void SET_VEHICLE_DAMAGE(int a0, float a1, float a2, float a3, float a4, float a5, bool a6) { return call<void>(id::SET_VEHICLE_DAMAGE, a0, a1, a2, a3, a4, a5, a6); }
inline void SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { return call<void>(id::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, a0); }
inline void SET_VEHICLE_DIRT_LEVEL(int a0, float a1) { return call<void>(id::SET_VEHICLE_DIRT_LEVEL, a0, a1); }
inline void SET_VEHICLE_DOORS_LOCKED(int a0, int a1) { return call<void>(id::SET_VEHICLE_DOORS_LOCKED, a0, a1); }
inline void SET_VEHICLE_DOORS_SHUT(int a0, bool a1) { return call<void>(id::SET_VEHICLE_DOORS_SHUT, a0, a1); }
inline void SET_VEHICLE_DOOR_BROKEN(int a0, int a1, bool a2) { return call<void>(id::SET_VEHICLE_DOOR_BROKEN, a0, a1, a2); }
inline void SET_VEHICLE_DOOR_OPEN(int a0, int a1, bool a2, bool a3) { return call<void>(id::SET_VEHICLE_DOOR_OPEN, a0, a1, a2, a3); }
inline void SET_VEHICLE_DOOR_SHUT(int a0, int a1, bool a2) { return call<void>(id::SET_VEHICLE_DOOR_SHUT, a0, a1, a2); }
inline void SET_VEHICLE_ENGINE_HEALTH(int a0, float a1) { return call<void>(id::SET_VEHICLE_ENGINE_HEALTH, a0, a1); }
inline void SET_VEHICLE_ENGINE_ON(int a0, bool a1, bool a2, bool a3) { return call<void>(id::SET_VEHICLE_ENGINE_ON, a0, a1, a2, a3); }
inline void SET_VEHICLE_FIXED(int a0) { return call<void>(id::SET_VEHICLE_FIXED, a0); }
inline void SET_VEHICLE_FORWARD_SPEED(int a0, float a1) { return call<void>(id::SET_VEHICLE_FORWARD_SPEED, a0, a1); }
inline void SET_VEHICLE_FULLBEAM(int a0, bool a1) { return call<void>(id::SET_VEHICLE_FULLBEAM, a0, a1); }
inline void SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER(int a0, bool a1) { return call<void>(id::SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER, a0, a1); }
inline void SET_VEHICLE_INDICATOR_LIGHTS(int a0, int a1, bool a2) { return call<void>(id::SET_VEHICLE_INDICATOR_LIGHTS, a0, a1, a2); }
inline void SET_VEHICLE_LIGHTS(int a0, int a1) { return call<void>(id::SET_VEHICLE_LIGHTS, a0, a1); }
inline void SET_VEHICLE_MOD(int a0, int a1, int a2, bool a3) { return call<void>(id::SET_VEHICLE_MOD, a0, a1, a2, a3); }
inline void SET_VEHICLE_MOD_KIT(int a0, int a1) { return call<void>(id::SET_VEHICLE_MOD_KIT, a0, a1); }
inline void SET_VEHICLE_NUMBER_PLATE_TEXT(int a0, const char* a1) { return call<void>(id::SET_VEHICLE_NUMBER_PLATE_TEXT, a0, a1); }
inline bool SET_VEHICLE_ON_GROUND_PROPERLY(int a0, float a1) { return call<bool>(id::SET_VEHICLE_ON_GROUND_PROPERLY, a0, a1); }
inline void SET_VEHICLE_RADIO_LOUD(int a0, bool a1) { return call<void>(id::SET_VEHICLE_RADIO_LOUD, a0, a1); }
inline void SET_VEHICLE_SEARCHLIGHT(int a0, bool a1, bool a2) { return call<void>(id::SET_VEHICLE_SEARCHLIGHT, a0, a1, a2); }
inline void SET_VEHICLE_SIREN(int a0, bool a1) { return call<void>(id::SET_VEHICLE_SIREN, a0, a1); }
inline void SET_VEHICLE_STEER_BIAS(int a0, float a1) { return call<void>(id::SET_VEHICLE_STEER_BIAS, a0, a1); }
inline void SET_VEHICLE_TYRES_CAN_BURST(int a0, bool a1) { return call<void>(id::SET_VEHICLE_TYRES_CAN_BURST, a0, a1); }
inline void SET_VEHICLE_TYRE_BURST(int a0, int a1, bool a2, float a3) { return call<void>(id::SET_VEHICLE_TYRE_BURST, a0, a1, a2, a3); }
inline void SET_VEHICLE_TYRE_SMOKE_COLOR(int a0, int a1, int a2, int a3) { return call<void>(id::SET_VEHICLE_TYRE_SMOKE_COLOR, a0, a1, a2, a3); }
inline void SET_VEHICLE_UNDRIVEABLE(int a0, bool a1) { return call<void>(id::SET_VEHICLE_UNDRIVEABLE, a0, a1); }
inline void SET_VEHICLE_WHEELS_CAN_BREAK(int a0, bool a1) { return call<void>(id::SET_VEHICLE_WHEELS_CAN_BREAK, a0, a1); }
inline void SET_VEHICLE_WINDOW_TINT(int a0, int a1) { return call<void>(id::SET_VEHICLE_WINDOW_TINT, a0, a1); }
inline void SET_VEH_RADIO_STATION(int a0, const char* a1) { return call<void>(id::SET_VEH_RADIO_STATION, a0, a1); }
inline void SET_WEATHER_TYPE_NOW_PERSIST(const char* a0) { return call<void>(id::SET_WEATHER_TYPE_NOW_PERSIST, a0); }
inline void SET_WEATHER_TYPE_OVERTIME_PERSIST(const char* a0, float a1) { return call<void>(id::SET_WEATHER_TYPE_OVERTIME_PERSIST, a0, a1); }
inline void SET_WIDESCREEN_BORDERS(bool a0, int a1) { return call<void>(id::SET_WIDESCREEN_BORDERS, a0, a1); }
inline void SET_WIND_DIRECTION(float a0) { return call<void>(id::SET_WIND_DIRECTION, a0); }
inline void SET_WIND_SPEED(float a0) { return call<void>(id::SET_WIND_SPEED, a0); }
inline void SHAKE_CAM(int a0, const char* a1, float a2) { return call<void>(id::SHAKE_CAM, a0, a1, a2); }
inline void SHAKE_GAMEPLAY_CAM(const char* a0, float a1) { return call<void>(id::SHAKE_GAMEPLAY_CAM, a0, a1); }
inline void SHOOT_SINGLE_BULLET_BETWEEN_COORDS(float a0, float a1, float a2, float a3, float a4, float a5, int a6, bool a7, unsigned a8, int a9, bool a10, bool a11, float a12) { return call<void>(id::SHOOT_SINGLE_BULLET_BETWEEN_COORDS, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12); }
inline void SKIP_RADIO_FORWARD() { return call<void>(id::SKIP_RADIO_FORWARD); }
inline void SMASH_VEHICLE_WINDOW(int a0, int a1) { return call<void>(id::SMASH_VEHICLE_WINDOW, a0, a1); }
inline void SPECIAL_ABILITY_FILL_METER(int a0, bool a1, int a2) { return call<void>(id::SPECIAL_ABILITY_FILL_METER, a0, a1, a2); }
inline int START_ENTITY_FIRE(int a0) { return call<int>(id::START_ENTITY_FIRE, a0); }
inline int START_SCRIPT_FIRE(float a0, float a1, float a2, int a3, bool a4) { return call<int>(id::START_SCRIPT_FIRE, a0, a1, a2, a3, a4); }
inline int START_SHAPE_TEST_LOS_PROBE(float a0, float a1, float a2, float a3, float a4, float a5, int a6, int a7, int a8) { return call<int>(id::START_SHAPE_TEST_LOS_PROBE, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void START_VEHICLE_ALARM(int a0) { return call<void>(id::START_VEHICLE_ALARM, a0); }
inline void START_VEHICLE_HORN(int a0, int a1, unsigned a2, bool a3) { return call<void>(id::START_VEHICLE_HORN, a0, a1, a2, a3); }
inline bool STAT_GET_INT(unsigned a0, int* a1, int a2) { return call<bool>(id::STAT_GET_INT, a0, a1, a2); }
inline bool STAT_SET_INT(unsigned a0, int a1, bool a2) { return call<bool>(id::STAT_SET_INT, a0, a1, a2); }
inline void STOP_ANIM_TASK(int a0, const char* a1, const char* a2, float a3) { return call<void>(id::STOP_ANIM_TASK, a0, a1, a2, a3); }
inline void STOP_CAM_SHAKING(int a0, bool a1) { return call<void>(id::STOP_CAM_SHAKING, a0, a1); }
inline void STOP_ENTITY_FIRE(int a0) { return call<void>(id::STOP_ENTITY_FIRE, a0); }
inline void STOP_GAMEPLAY_CAM_SHAKING(bool a0) { return call<void>(id::STOP_GAMEPLAY_CAM_SHAKING, a0); }
inline void STOP_GAMEPLAY_HINT(bool a0) { return call<void>(id::STOP_GAMEPLAY_HINT, a0); }
inline void TASK_AIM_GUN_AT_COORD(int a0, float a1, float a2, float a3, int a4, bool a5, bool a6) { return call<void>(id::TASK_AIM_GUN_AT_COORD, a0, a1, a2, a3, a4, a5, a6); }
inline void TASK_AIM_GUN_AT_ENTITY(int a0, int a1, int a2, bool a3) { return call<void>(id::TASK_AIM_GUN_AT_ENTITY, a0, a1, a2, a3); }
inline void TASK_BOAT_MISSION(int a0, int a1, int a2, int a3, float a4, float a5, float a6, int a7, float a8, int a9, float a10, int a11) { return call<void>(id::TASK_BOAT_MISSION, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11); }
inline void TASK_CHAT_TO_PED(int a0, int a1, int a2, float a3, float a4, float a5, float a6, float a7) { return call<void>(id::TASK_CHAT_TO_PED, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void TASK_CLEAR_LOOK_AT(int a0) { return call<void>(id::TASK_CLEAR_LOOK_AT, a0); }
inline void TASK_CLIMB(int a0, bool a1) { return call<void>(id::TASK_CLIMB, a0, a1); }
inline void TASK_COMBAT_PED(int a0, int a1, int a2, int a3) { return call<void>(id::TASK_COMBAT_PED, a0, a1, a2, a3); }
inline void TASK_COWER(int a0, int a1) { return call<void>(id::TASK_COWER, a0, a1); }
inline void TASK_ENTER_VEHICLE(int a0, int a1, int a2, int a3, float a4, int a5, const char* a6) { return call<void>(id::TASK_ENTER_VEHICLE, a0, a1, a2, a3, a4, a5, a6); }
inline void TASK_FOLLOW_NAV_MESH_TO_COORD(int a0, float a1, float a2, float a3, float a4, int a5, float a6, int a7, float a8) { return call<void>(id::TASK_FOLLOW_NAV_MESH_TO_COORD, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void TASK_FOLLOW_TO_OFFSET_OF_ENTITY(int a0, int a1, float a2, float a3, float a4, float a5, int a6, float a7, bool a8) { return call<void>(id::TASK_FOLLOW_TO_OFFSET_OF_ENTITY, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void TASK_GO_STRAIGHT_TO_COORD(int a0, float a1, float a2, float a3, float a4, int a5, float a6, float a7) { return call<void>(id::TASK_GO_STRAIGHT_TO_COORD, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void TASK_GO_TO_COORD_ANY_MEANS(int a0, float a1, float a2, float a3, float a4, int a5, bool a6, int a7, float a8) { return call<void>(id::TASK_GO_TO_COORD_ANY_MEANS, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void TASK_GO_TO_ENTITY(int a0, int a1, int a2, float a3, float a4, float a5, int a6) { return call<void>(id::TASK_GO_TO_ENTITY, a0, a1, a2, a3, a4, a5, a6); }
inline void TASK_HANDS_UP(int a0, int a1, int a2, int a3, int a4) { return call<void>(id::TASK_HANDS_UP, a0, a1, a2, a3, a4); }
inline void TASK_HELI_MISSION(int a0, int a1, int a2, int a3, float a4, float a5, float a6, int a7, float a8, float a9, float a10, int a11, int a12, float a13, int a14) { return call<void>(id::TASK_HELI_MISSION, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14); }
inline void TASK_LEAVE_ANY_VEHICLE(int a0, int a1, int a2) { return call<void>(id::TASK_LEAVE_ANY_VEHICLE, a0, a1, a2); }
inline void TASK_LEAVE_VEHICLE(int a0, int a1, int a2) { return call<void>(id::TASK_LEAVE_VEHICLE, a0, a1, a2); }
inline void TASK_LOOK_AT_COORD(int a0, float a1, float a2, float a3, int a4, int a5, int a6) { return call<void>(id::TASK_LOOK_AT_COORD, a0, a1, a2, a3, a4, a5, a6); }
inline void TASK_LOOK_AT_ENTITY(int a0, int a1, int a2, int a3, int a4) { return call<void>(id::TASK_LOOK_AT_ENTITY, a0, a1, a2, a3, a4); }
inline void TASK_PLAY_ANIM(int a0, const char* a1, const char* a2, float a3, float a4, int a5, int a6, float a7, bool a8, bool a9, bool a10) { return call<void>(id::TASK_PLAY_ANIM, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
inline void TASK_SMART_FLEE_COORD(int a0, float a1, float a2, float a3, float a4, int a5, bool a6, bool a7) { return call<void>(id::TASK_SMART_FLEE_COORD, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void TASK_SMART_FLEE_PED(int a0, int a1, float a2, int a3, bool a4, bool a5) { return call<void>(id::TASK_SMART_FLEE_PED, a0, a1, a2, a3, a4, a5); }
inline void TASK_STAND_STILL(int a0, int a1) { return call<void>(id::TASK_STAND_STILL, a0, a1); }
inline void TASK_START_SCENARIO_AT_POSITION(int a0, const char* a1, float a2, float a3, float a4, float a5, int a6, bool a7, bool a8) { return call<void>(id::TASK_START_SCENARIO_AT_POSITION, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void TASK_START_SCENARIO_IN_PLACE(int a0, const char* a1, int a2, bool a3) { return call<void>(id::TASK_START_SCENARIO_IN_PLACE, a0, a1, a2, a3); }
inline void TASK_TURN_PED_TO_FACE_COORD(int a0, float a1, float a2, float a3, int a4) { return call<void>(id::TASK_TURN_PED_TO_FACE_COORD, a0, a1, a2, a3, a4); }
inline void TASK_TURN_PED_TO_FACE_ENTITY(int a0, int a1, int a2) { return call<void>(id::TASK_TURN_PED_TO_FACE_ENTITY, a0, a1, a2); }
inline void TASK_USE_MOBILE_PHONE_TIMED(int a0, int a1) { return call<void>(id::TASK_USE_MOBILE_PHONE_TIMED, a0, a1); }
inline void TASK_USE_NEAREST_SCENARIO_TO_COORD(int a0, float a1, float a2, float a3, float a4, int a5) { return call<void>(id::TASK_USE_NEAREST_SCENARIO_TO_COORD, a0, a1, a2, a3, a4, a5); }
inline void TASK_VEHICLE_CHASE(int a0, int a1) { return call<void>(id::TASK_VEHICLE_CHASE, a0, a1); }
inline void TASK_VEHICLE_DRIVE_TO_COORD(int a0, int a1, float a2, float a3, float a4, float a5, int a6, unsigned a7, int a8, float a9, float a10) { return call<void>(id::TASK_VEHICLE_DRIVE_TO_COORD, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
inline void TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(int a0, int a1, float a2, float a3, float a4, float a5, int a6, float a7) { return call<void>(id::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE, a0, a1, a2, a3, a4, a5, a6, a7); }
inline void TASK_VEHICLE_DRIVE_WANDER(int a0, int a1, float a2, int a3) { return call<void>(id::TASK_VEHICLE_DRIVE_WANDER, a0, a1, a2, a3); }
inline void TASK_VEHICLE_ESCORT(int a0, int a1, int a2, int a3, float a4, int a5, float a6, int a7, float a8) { return call<void>(id::TASK_VEHICLE_ESCORT, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void TASK_VEHICLE_MISSION(int a0, int a1, int a2, int a3, float a4, int a5, float a6, float a7, bool a8) { return call<void>(id::TASK_VEHICLE_MISSION, a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void TASK_VEHICLE_TEMP_ACTION(int a0, int a1, int a2, int a3) { return call<void>(id::TASK_VEHICLE_TEMP_ACTION, a0, a1, a2, a3); }
inline void TASK_WANDER_IN_AREA(int a0, float a1, float a2, float a3, float a4, float a5, float a6) { return call<void>(id::TASK_WANDER_IN_AREA, a0, a1, a2, a3, a4, a5, a6); }
inline void TASK_WANDER_STANDARD(int a0, float a1, int a2) { return call<void>(id::TASK_WANDER_STANDARD, a0, a1, a2); }
inline void TOGGLE_VEHICLE_MOD(int a0, int a1, bool a2) { return call<void>(id::TOGGLE_VEHICLE_MOD, a0, a1, a2); }
inline bool TRIGGER_SCREENBLUR_FADE_IN(float a0) { return call<bool>(id::TRIGGER_SCREENBLUR_FADE_IN, a0); }
inline bool TRIGGER_SCREENBLUR_FADE_OUT(float a0) { return call<bool>(id::TRIGGER_SCREENBLUR_FADE_OUT, a0); }
inline void UNLOAD_ALL_CLOUD_HATS() { return call<void>(id::UNLOAD_ALL_CLOUD_HATS); }
inline void WATER_OVERRIDE_SET_OCEANWAVEAMPLITUDE(float a0) { return call<void>(id::WATER_OVERRIDE_SET_OCEANWAVEAMPLITUDE, a0); }
inline void WATER_OVERRIDE_SET_OCEANWAVEMAXAMPLITUDE(float a0) { return call<void>(id::WATER_OVERRIDE_SET_OCEANWAVEMAXAMPLITUDE, a0); }
inline void WATER_OVERRIDE_SET_OCEANWAVEMINAMPLITUDE(float a0) { return call<void>(id::WATER_OVERRIDE_SET_OCEANWAVEMINAMPLITUDE, a0); }
inline void WATER_OVERRIDE_SET_SHOREWAVEAMPLITUDE(float a0) { return call<void>(id::WATER_OVERRIDE_SET_SHOREWAVEAMPLITUDE, a0); }
inline void WATER_OVERRIDE_SET_SHOREWAVEMAXAMPLITUDE(float a0) { return call<void>(id::WATER_OVERRIDE_SET_SHOREWAVEMAXAMPLITUDE, a0); }
inline void WATER_OVERRIDE_SET_STRENGTH(float a0) { return call<void>(id::WATER_OVERRIDE_SET_STRENGTH, a0); }
}
