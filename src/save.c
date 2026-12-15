#include "save.h" // Подключает объявления функций сохранения и загрузки.

#include <stdio.h> // Подключает функции работы с текстовыми файлами.
#include <stdlib.h> // Подключает calloc() и free().
#include <string.h> // Подключает проверку и копирование имени.

#include "backpack.h" // Подключает пересчёт веса рюкзака после загрузки.
#include "utils.h" // Подключает размеры строк, слотов и каталога предметов.

#define SAVE_FORMAT_VERSION 1 // Задаёт текущую версию текстового формата сохранения.
#define MAX_SAVED_CAPACITY 1000000.0 // Ограничивает допустимую вместимость рюкзака в файле сохранения.

// Проверяет загруженные характеристики фермера и его инвентарь.
static int save_data_is_valid(const Player *player, int day, int hour) { // Возвращает 1 для допустимых значений и 0 для ошибочных.
    if (player == NULL) return 0; // Отклоняет отсутствующую структуру персонажа.
    if (player->name[0] == '\0' || is_blank(player->name)) return 0; // Отклоняет пустое или состоящее из пробелов имя.
    if (char_count(player->name) > MAX_FARMER_NAME_LEN) return 0; // Проверяет максимальную длину имени.
    if (player->max_hp <= 0 || player->hp < 0 || player->hp > player->max_hp) return 0; // Проверяет текущее и максимальное здоровье.
    if (player->max_stamina <= 0 || player->stamina < 0 || player->stamina > player->max_stamina) return 0; // Проверяет текущую и максимальную выносливость.
    if (player->attack < 0 || player->defense < 0 || player->gold < 0) return 0; // Отклоняет отрицательную атаку, защиту или золото.
    if (!(player->backpack.max_capacity >= START_BACKPACK_CAPACITY && player->backpack.max_capacity <= MAX_SAVED_CAPACITY)) return 0; // Проверяет вместимость и отклоняет нечисловые значения.
    if (day < START_DAY || hour < 0 || hour >= HOURS_IN_DAY) return 0; // Проверяет сохранённый игровой день и час.
    if (player->stats.max_floor_reached < 0 || player->stats.max_damage_dealt < 0 || player->stats.max_damage_received < 0) return 0; // Проверяет неотрицательные рекорды статистики.
    for (int slot = 0; slot < INVENTORY_SIZE; slot++) { // Перебирает все ячейки рюкзака.
        if (player->backpack.slots[slot] < EMPTY_ITEM_ID || player->backpack.slots[slot] >= MAX_ITEMS) return 0; // Отклоняет ID предмета вне каталога.
    } // Завершает проверку предметов.
    return 1; // Подтверждает, что все проверяемые значения допустимы.
} // Завершает проверку структуры сохранения.

// Сохраняет данные персонажа строками, не записывая адреса указателей.
int save_profile(const char *filename, const Player *player, int current_day, int current_hour) { // Возвращает 1 при успехе и 0 при ошибке.
    if (filename == NULL || !save_data_is_valid(player, current_day, current_hour)) return 0; // Проверяет путь, персонажа и игровое время до открытия файла.
    FILE *file = fopen(filename, "w"); // Открывает файл для создания или полной перезаписи сохранения.
    if (file == NULL) return 0; // Сообщает об ошибке, если файл открыть не удалось.
    int write_ok = fprintf(file, "FARMER_SAVE %d\n", SAVE_FORMAT_VERSION) > 0; // Записывает сигнатуру и версию формата.
    write_ok = write_ok && fprintf(file, "%s\n", player->name) > 0; // Записывает имя отдельной строкой, сохраняя пробелы.
    write_ok = write_ok && fprintf(file, "%d %d %d %d %d %d %d %d %d %d\n", player->hp, player->max_hp, player->stamina, player->max_stamina, player->attack, player->defense, player->gold, player->x, player->y, current_day) > 0; // Записывает основные характеристики, координаты и игровой день.
    write_ok = write_ok && fprintf(file, "%d\n", current_hour) > 0; // Записывает игровой час.
    for (int slot = 0; write_ok && slot < INVENTORY_SIZE; slot++) { // Записывает ID предметов по одному, пока запись проходит успешно.
        write_ok = fprintf(file, "%d%c", player->backpack.slots[slot], slot + 1 == INVENTORY_SIZE ? '\n' : ' ') > 0; // Записывает ID слота и разделитель.
    } // Завершает запись содержимого рюкзака.
    write_ok = write_ok && fprintf(file, "%.2f\n", player->backpack.max_capacity) > 0; // Записывает постоянную вместимость рюкзака.
    write_ok = write_ok && fprintf(file, "%llu %llu %llu %llu %llu\n", player->stats.total_steps, player->stats.trees_gathered, player->stats.rocks_gathered, player->stats.healing_items_used, player->stats.monsters_defeated) > 0; // Записывает счётчики действий.
    write_ok = write_ok && fprintf(file, "%d %d %d\n", player->stats.max_floor_reached, player->stats.max_damage_dealt, player->stats.max_damage_received) > 0; // Записывает рекорд глубины и рекорды урона.
    write_ok = write_ok && fprintf(file, "%llu %llu\n", player->stats.fastest_floor_seconds, player->stats.total_play_seconds) > 0; // Записывает рекорд времени этажа и суммарное время.
    if (fclose(file) != 0) write_ok = 0; // Учитывает ошибку записи буфера при закрытии файла.
    return write_ok; // Возвращает результат записи вызывающему коду.
} // Завершает сохранение профиля.

// Сохраняет Player прямой бинарной записью структуры и игрового времени.
int save_profile_binary(const char *filename, const Player *player, int current_day, int current_hour) { // Возвращает 1 при успешной записи и 0 при ошибке.
    if (filename == NULL || !save_data_is_valid(player, current_day, current_hour)) return 0; // Проверяет путь и профиль перед записью.
    FILE *file = fopen(filename, "wb"); // Открывает бинарный файл для создания или перезаписи.
    if (file == NULL) return 0; // Сообщает, что бинарный файл открыть не удалось.
    const char signature[16] = "FARMER_BIN_V1"; // Задаёт сигнатуру бинарного формата с завершающими нулями.
    int version = SAVE_FORMAT_VERSION; // Сохраняет версию структуры в файле.
    int write_ok = fwrite(signature, sizeof(signature), 1, file) == 1; // Записывает сигнатуру бинарного сохранения.
    write_ok = write_ok && fwrite(&version, sizeof(version), 1, file) == 1; // Записывает версию формата.
    write_ok = write_ok && fwrite(player, sizeof(*player), 1, file) == 1; // Записывает все поля Player одним бинарным блоком.
    write_ok = write_ok && fwrite(&current_day, sizeof(current_day), 1, file) == 1; // Записывает игровой день.
    write_ok = write_ok && fwrite(&current_hour, sizeof(current_hour), 1, file) == 1; // Записывает игровой час.
    if (fclose(file) != 0) write_ok = 0; // Учитывает ошибку записи при закрытии бинарного файла.
    return write_ok; // Возвращает результат бинарной записи.
} // Завершает бинарное сохранение профиля.

// Загружает профиль во временную структуру и принимает его только после полной проверки.
Player *load_profile(const char *filename, int *current_day, int *current_hour) { // Возвращает новую структуру игрока или NULL при ошибке.
    if (filename == NULL || current_day == NULL || current_hour == NULL) return NULL; // Проверяет путь и адреса выходных значений.
    FILE *file = fopen(filename, "r"); // Открывает файл сохранения для чтения.
    if (file == NULL) return NULL; // Возвращает ошибку, если файла нет или он недоступен.
    Player *player = calloc(1, sizeof(*player)); // Выделяет и обнуляет временную структуру персонажа.
    if (player == NULL) { // Проверяет успешность выделения памяти.
        fclose(file); // Закрывает файл при нехватке памяти.
        return NULL; // Сообщает вызывающему коду об ошибке.
    } // Завершает обработку ошибки выделения.
    char signature[32]; // Хранит сигнатуру формата из первой строки.
    int version = 0; // Хранит номер версии файла сохранения.
    int loaded_day = 0; // Временно хранит загруженный игровой день.
    int loaded_hour = 0; // Временно хранит загруженный игровой час.
    int read_ok = fscanf(file, "%31s %d", signature, &version) == 2; // Читает сигнатуру формата и его версию.
    int separator = fgetc(file); // Считывает перевод строки после заголовка.
    read_ok = read_ok && separator == '\n'; // Проверяет правильность разделителя заголовка.
    read_ok = read_ok && fgets(player->name, sizeof(player->name), file) != NULL; // Читает имя, включая пробелы.
    if (read_ok) { // Удаляет завершающий перевод строки, если имя было прочитано.
        size_t name_length = strlen(player->name); // Находит длину считанного имени в байтах.
        if (name_length > 0 && player->name[name_length - 1] == '\n') player->name[name_length - 1] = '\0'; // Завершает имя вместо символа новой строки.
    } // Завершает обработку строки имени.
    read_ok = read_ok && strcmp(signature, "FARMER_SAVE") == 0 && version == SAVE_FORMAT_VERSION; // Проверяет формат и поддерживаемую версию.
    read_ok = read_ok && fscanf(file, "%d %d %d %d %d %d %d %d %d %d", &player->hp, &player->max_hp, &player->stamina, &player->max_stamina, &player->attack, &player->defense, &player->gold, &player->x, &player->y, &loaded_day) == 10; // Читает основные характеристики фермера и игровой день.
    read_ok = read_ok && fscanf(file, "%d", &loaded_hour) == 1; // Читает игровой час.
    for (int slot = 0; read_ok && slot < INVENTORY_SIZE; slot++) { // Читает ID всех слотов рюкзака.
        read_ok = fscanf(file, "%d", &player->backpack.slots[slot]) == 1; // Загружает ID предмета в текущий слот.
    } // Завершает чтение слотов рюкзака.
    read_ok = read_ok && fscanf(file, "%lf", &player->backpack.max_capacity) == 1; // Читает постоянную вместимость рюкзака.
    read_ok = read_ok && fscanf(file, "%llu %llu %llu %llu %llu", &player->stats.total_steps, &player->stats.trees_gathered, &player->stats.rocks_gathered, &player->stats.healing_items_used, &player->stats.monsters_defeated) == 5; // Читает счётчики действий персонажа.
    read_ok = read_ok && fscanf(file, "%d %d %d", &player->stats.max_floor_reached, &player->stats.max_damage_dealt, &player->stats.max_damage_received) == 3; // Читает рекорд этажа и максимальный урон.
    read_ok = read_ok && fscanf(file, "%llu %llu", &player->stats.fastest_floor_seconds, &player->stats.total_play_seconds) == 2; // Читает временные рекорды и суммарное время.
    int trailing_character = 0; // Хранит возможный лишний символ после данных сохранения.
    while ((trailing_character = fgetc(file)) != EOF) { // Проверяет остаток файла до его конца.
        if (trailing_character != ' ' && trailing_character != '\t' && trailing_character != '\r' && trailing_character != '\n') read_ok = 0; // Отклоняет посторонние данные после ожидаемых полей.
    } // Завершает проверку конца файла.
    fclose(file); // Закрывает файл после чтения всех полей.
    backpack_recalculate(&player->backpack); // Пересчитывает производные вес и статус по слотам.
    if (!read_ok || !save_data_is_valid(player, loaded_day, loaded_hour)) { // Проверяет целостность чтения и допустимость всех значений.
        player_free(&player); // Освобождает временного игрока и печатает адрес его структуры.
        return NULL; // Не передаёт вызывающему коду неполный или ошибочный профиль.
    } // Завершает проверку загруженного профиля.
    *current_day = loaded_day; // Передаёт вызывающему коду сохранённый игровой день.
    *current_hour = loaded_hour; // Передаёт вызывающему коду сохранённый игровой час.
    return player; // Передаёт вызывающему коду полностью загруженного фермера.
} // Завершает загрузку профиля.

// Загружает прямой бинарный дамп Player и проверяет его данные.
Player *load_profile_binary(const char *filename, int *current_day, int *current_hour) { // Возвращает загруженного фермера или NULL при ошибке.
    if (filename == NULL || current_day == NULL || current_hour == NULL) return NULL; // Проверяет путь и выходные адреса.
    FILE *file = fopen(filename, "rb"); // Открывает бинарный файл для чтения.
    if (file == NULL) return NULL; // Возвращает ошибку, если файл недоступен.
    Player *player = calloc(1, sizeof(*player)); // Выделяет временную структуру для загруженного фермера.
    if (player == NULL) { // Проверяет выделение памяти.
        fclose(file); // Закрывает файл при нехватке памяти.
        return NULL; // Сообщает о неудачной загрузке.
    } // Завершает обработку ошибки выделения.
    char signature[16] = {0}; // Подготавливает буфер сигнатуры бинарного формата.
    int version = 0; // Подготавливает переменную версии формата.
    int loaded_day = 0; // Подготавливает временную переменную игрового дня.
    int loaded_hour = 0; // Подготавливает временную переменную игрового часа.
    int read_ok = fread(signature, sizeof(signature), 1, file) == 1; // Считывает сигнатуру файла.
    read_ok = read_ok && fread(&version, sizeof(version), 1, file) == 1; // Считывает версию бинарного формата.
    read_ok = read_ok && fread(player, sizeof(*player), 1, file) == 1; // Загружает бинарный блок структуры Player.
    read_ok = read_ok && fread(&loaded_day, sizeof(loaded_day), 1, file) == 1; // Считывает игровой день.
    read_ok = read_ok && fread(&loaded_hour, sizeof(loaded_hour), 1, file) == 1; // Считывает игровой час.
    int trailing_byte = fgetc(file); // Проверяет, остались ли посторонние байты после ожидаемых данных.
    fclose(file); // Закрывает бинарный файл после чтения.
    backpack_recalculate(&player->backpack); // Пересчитывает производные вес и статус рюкзака.
    if (!read_ok || trailing_byte != EOF || strcmp(signature, "FARMER_BIN_V1") != 0 || version != SAVE_FORMAT_VERSION || !save_data_is_valid(player, loaded_day, loaded_hour)) { // Проверяет сигнатуру, версию, длину и допустимость данных.
        player_free(&player); // Освобождает временную структуру некорректного сохранения.
        return NULL; // Не передаёт вызывающему коду повреждённый профиль.
    } // Завершает проверку бинарного сохранения.
    *current_day = loaded_day; // Передаёт вызывающему коду сохранённый игровой день.
    *current_hour = loaded_hour; // Передаёт вызывающему коду сохранённый игровой час.
    return player; // Возвращает полностью загруженного фермера.
} // Завершает бинарную загрузку профиля.

// Определяет размер сохранения для сравнительной сводки.
long save_file_size(const char *filename) { // Возвращает размер файла в байтах либо -1 при ошибке.
    if (filename == NULL) return -1; // Отклоняет отсутствующее имя файла.
    FILE *file = fopen(filename, "rb"); // Открывает существующий файл в бинарном режиме для измерения.
    if (file == NULL) return -1; // Возвращает ошибку, если файл не существует или недоступен.
    long size = -1; // Устанавливает значение ошибки до успешного измерения.
    if (fseek(file, 0, SEEK_END) == 0) size = ftell(file); // Переходит в конец и получает размер в байтах.
    fclose(file); // Закрывает файл после определения размера.
    return size; // Возвращает размер файла или код ошибки.
} // Завершает измерение размера сохранения.
