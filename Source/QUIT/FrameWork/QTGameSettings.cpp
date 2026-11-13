#include "QTGameSettings.h"

UQTGameSettings::UQTGameSettings()
{
	min_players_to_start = 4;
	start_delay = 3.0f;
	match_duration = 720.0;
	letter_release_ratio = 0.3f;
	general_item_respawn_delay = 0.1f;
	timer_check_interval = 0.1f;
}
