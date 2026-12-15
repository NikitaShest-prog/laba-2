#ifndef SAVE_H // Защищает заголовок от повторного подключения.
#define SAVE_H // Начинает защиту заголовочного файла.

#include "player.h" // Подключает структуры Player, Backpack и Stats.

int save_profile(const char *filename, const Player *player, int current_day, int current_hour); // Записывает профиль и игровое время в текстовый файл.
Player *load_profile(const char *filename, int *current_day, int *current_hour); // Загружает проверенный профиль и возвращает новую структуру Player.
int save_profile_binary(const char *filename, const Player *player, int current_day, int current_hour); // Записывает Player и игровое время в бинарный файл.
Player *load_profile_binary(const char *filename, int *current_day, int *current_hour); // Загружает и проверяет бинарный профиль.
long save_file_size(const char *filename); // Возвращает размер файла в байтах или -1 при ошибке.

#endif // Завершает защиту заголовочного файла.
