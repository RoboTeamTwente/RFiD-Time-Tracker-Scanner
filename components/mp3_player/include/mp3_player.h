#ifndef MP3_PLAYER_H
#define MP3_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initializes the MP3 player module.
 */
void mp3_player_init(void);

/**
 * @brief Plays a specific track from a specified folder.
 * @param folder The folder number
 * @param track The track number within the folder
 */
void mp3_player_play_track(uint8_t folder, uint8_t track);

/**
 * @brief Pauses the current playback.
 */
void mp3_player_pause(void);

/**
 * @brief Resumes playback.
 */
void mp3_player_resume(void);

/**
 * @brief Stops playback.
 */
void mp3_player_stop(void);

/**
 * @brief Sets the playback volume.
 * @param volume The volume level to set.
 */
void mp3_player_set_volume(uint8_t volume);


bool mp3_player_is_playing(void);

#endif // MP3_PLAYER_H