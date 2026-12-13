#include "player.h"

#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "utils.h"

// Переводит игровое время вперёд и учитывает переход через полночь.
void work_through(int *current_day, int *current_hour, int hours) {
    int total_hours = *current_hour + hours;
    *current_day += total_hours / HOURS_IN_DAY;
    *current_hour = total_hours % HOURS_IN_DAY;
}

// Показывает текущий игровой день и час.
void current_time(int day, int hour) {
    printf("Текущее время: День %d, %02d:00\n", day, hour);
}

// Выделяет память для фермера и задаёт ему стартовые данные.
Player *player_create(void) { // Создаёт динамическую структуру игрока.
    Player *player = malloc(sizeof(*player)); // Выделяет память под структуру Player.
    if (player == NULL) { // Проверяет результат выделения памяти.
        printf("Не удалось выделить память для персонажа.\n"); // Сообщает об ошибке выделения.
        return NULL; // Возвращает пустой указатель вызывающему коду.
    } // Завершает проверку памяти.
    *player = (Player){0}; // Обнуляет все поля перед заполнением.
    player->stats = (Stats){0}; // Обнуляет статистику нового персонажа.
    read_line("Как зовут вашего фермера? ", player->name, sizeof(player->name), MAX_FARMER_NAME_LEN); // Запрашивает и сохраняет имя.
    player->hp = STARTING_HP; // Задаёт текущее здоровье.
    player->max_hp = STARTING_HP; // Задаёт максимальное здоровье.
    player->stamina = STARTING_STAMINA; // Задаёт текущую выносливость.
    player->max_stamina = STARTING_STAMINA; // Задаёт максимальную выносливость.
    player->attack = STARTING_ATTACK; // Задаёт начальную силу удара и добычи.
    player->defense = STARTING_DEFENSE; // Задаёт начальную защиту.
    player->gold = STARTING_GOLD; // Задаёт стартовый баланс золота.
    const int initial_slots[INVENTORY_SIZE] = {0, 1, 3, 5, 5, 0, 2, 9, 1, 0}; // Сохраняет прежний пример стартовых предметов.
    backpack_init(&player->backpack, initial_slots); // Инициализирует рюкзак и пересчитывает его вес.
    printf("Персонаж %s создан.\n", player->name); // Подтверждает успешное создание персонажа.
    return player; // Передаёт указатель на созданную структуру.
} // Завершает создание персонажа.

// Освобождает структуру игрока и обнуляет переданный указатель.
void player_free(Player **player) { // Принимает адрес указателя, чтобы установить его в NULL.
    if (player == NULL || *player == NULL) return; // Не освобождает несуществующий объект.
    void *address = (void *)*player; // Сохраняет адрес для сообщения после освобождения.
    free(*player); // Освобождает память структуры персонажа.
    *player = NULL; // Предотвращает повторное использование освобождённого адреса.
    printf("Память структуры по адресу %p освобождена\n", address); // Выводит требуемое отладочное сообщение.
} // Завершает освобождение персонажа.

// Показывает характеристики игрока, системные дату и время, а также рюкзак.
void player_show_card(const Player *player, int day, int hour, const char item_names[][MAX_NAME_LEN]) { // Печатает карточку персонажа.
    if (player == NULL) { // Проверяет, создан ли персонаж.
        printf("Персонаж ещё не создан.\n"); // Предупреждает пользователя.
        return; // Возвращается в меню без обращения к полям NULL.
    } // Завершает проверку указателя.
    time_t now = time(NULL); // Получает текущее системное время.
    struct tm *local_time = localtime(&now); // Преобразует время в локальную дату и часы.
    char date_time[DATE_TIME_BUFFER_SIZE] = "дата и время недоступны"; // Задаёт буфер для времени и запасного текста на случай ошибки.
    if (local_time != NULL) strftime(date_time, sizeof(date_time), "%Y-%m-%d %H:%M", local_time); // Форматирует системные дату и время.
    printf("\n=== Карточка фермера ===\n"); // Печатает заголовок карточки.
    printf("Имя: %s\n", player->name); // Показывает имя игрока.
    printf("Здоровье: %d/%d\n", player->hp, player->max_hp); // Показывает текущее и максимальное здоровье.
    printf("Выносливость: %d/%d\n", player->stamina, player->max_stamina); // Показывает текущую и максимальную выносливость.
    printf("Атака: %d\n", player->attack); // Показывает силу удара и добычи.
    printf("Защита: %d\n", player->defense); // Показывает защиту от атак.
    printf("Золото: %d\n", player->gold); // Показывает баланс игрока.
    printf("Координаты: x=%d, y=%d\n", player->x, player->y); // Показывает координаты персонажа.
    printf("Системные дата и время: %s\n", date_time); // Показывает дату и время компьютера.
    current_time(day, hour); // Показывает игровые день и час.
    show_inventory(&player->backpack, item_names); // Показывает слоты и состояние рюкзака.
} // Завершает показ карточки персонажа.

// Показывает все накопленные рекорды и счётчики выбранного фермера.
void player_show_stats(const Player *player) { // Выводит статистику, не изменяя структуру персонажа.
    if (player == NULL) { // Проверяет, создан ли фермер.
        printf("Сначала создайте или загрузите персонажа.\n"); // Объясняет, почему статистику показать нельзя.
        return; // Завершает функцию без обращения к пустому указателю.
    } // Завершает проверку указателя.
    printf("\n=== Статистика фермера %s ===\n", player->name); // Показывает заголовок и имя персонажа.
    printf("Шагов в походах: %llu\n", player->stats.total_steps); // Показывает число успешных шагов.
    printf("Добыто деревьев: %llu\n", player->stats.trees_gathered); // Показывает число добытых деревьев.
    printf("Добыто камней: %llu\n", player->stats.rocks_gathered); // Показывает число добытых камней.
    printf("Использовано целебных объектов: %llu\n", player->stats.healing_items_used); // Показывает число собранных целебных объектов.
    printf("Побеждено противников: %llu\n", player->stats.monsters_defeated); // Показывает число побеждённых противников.
    printf("Рекорд глубины: этаж %d\n", player->stats.max_floor_reached); // Показывает самый глубокий достигнутый этаж.
    printf("Максимальный нанесённый урон: %d\n", player->stats.max_damage_dealt); // Показывает максимальный урон игрока за один удар.
    printf("Максимальный полученный урон: %d\n", player->stats.max_damage_received); // Показывает максимальный урон по игроку за один удар.
    if (player->stats.fastest_floor_seconds == 0) printf("Рекорд скорости этажа: пока нет\n"); // Сообщает, что завершённых переходов пока нет.
    else printf("Рекорд скорости этажа: %llu секунд\n", player->stats.fastest_floor_seconds); // Показывает лучшее время прохождения этажа.
    printf("Всего времени в походах: %llu секунд\n", player->stats.total_play_seconds); // Показывает накопленное реальное время походов.
} // Завершает показ статистики персонажа.

// Переводит фермера на утро следующего дня и полностью восстанавливает его.
void menu_sleep(Player *player, int *current_day, int *current_hour) { // Обрабатывает отдых персонажа.
    if (player == NULL) { // Проверяет, создан ли персонаж.
        printf("Сначала создайте персонажа.\n"); // Сообщает, что отдыхать некому.
        return; // Возвращается в меню без изменения времени.
    } // Завершает проверку игрока.
    if (current_day == NULL || current_hour == NULL) { // Проверяет указатели игрового времени.
        printf("Не удалось обновить игровое время.\n"); // Сообщает об ошибке данных времени.
        return; // Возвращается в меню без изменения характеристик.
    } // Завершает проверку указателей времени.
    (*current_day)++; // Переводит игровой календарь на следующий день.
    *current_hour = START_HOUR; // Устанавливает утреннее время начала дня.
    player->hp = player->max_hp; // Полностью восстанавливает здоровье.
    player->stamina = player->max_stamina; // Полностью восстанавливает выносливость.
    printf("Фермер отдохнул. День %d, %02d:00; здоровье %d/%d; выносливость %d/%d.\n", *current_day, *current_hour, player->hp, player->max_hp, player->stamina, player->max_stamina); // Показывает результат отдыха.
} // Завершает обработку отдыха.
