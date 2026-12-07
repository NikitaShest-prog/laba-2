#include "entity.h" // Подключает объявление EntityType и прототип функции модуля.

#include <stdio.h> // Подключает вывод отладочного сообщения при освобождении массива.
#include <stdlib.h> // Подключает функции malloc/calloc, free и rand.

#include "map.h" // Подключает символы клеток и границы карты.
#include "utils.h" // Подключает общий масштаб процентов.

// Возвращает текстовое название указанного типа объекта игрового мира.
const char *entity_type_name(EntityType type) { // Реализует преобразование типа сущности в строку.
    switch (type) { // Выбирает название по значению перечисления.
        case ENT_TREE: return "дерево"; // Возвращает название добываемого дерева.
        case ENT_ROCK: return "камень"; // Возвращает название добываемого камня.
        case ENT_HEAL: return "лечебный объект"; // Возвращает название аптечки или целебного куста.
        case ENT_MONSTER: return "монстр"; // Возвращает название обычного противника.
        case ENT_CHEST: return "сундук"; // Возвращает название сундука варианта 9.
        case ENT_MIMIC: return "мимик"; // Возвращает название мимика варианта 9.
        default: return "неизвестный объект"; // Обрабатывает ошибочное значение перечисления.
    } // Завершает выбор названия типа.
} // Завершает функцию преобразования типа сущности.

// Наносит сущности урон, обнуляя здоровье и отмечая гибель при необходимости.
int entity_take_damage(Entity *entity, int damage) { // Возвращает оставшееся здоровье или прочность цели.
    if (entity == NULL || !entity->is_alive || damage <= 0) return entity == NULL ? 0 : entity->hp; // Игнорирует отсутствующую цель и некорректный урон.
    entity->hp -= damage; // Уменьшает здоровье или прочность на величину урона.
    if (entity->hp <= 0) { // Проверяет, уничтожен ли объект.
        entity->hp = 0; // Не оставляет отрицательное здоровье.
        entity->is_alive = 0; // Помечает сущность уничтоженной.
    } // Завершает обработку уничтожения.
    return entity->hp; // Возвращает текущее значение здоровья или прочности.
} // Завершает нанесение урона сущности.

// Выбирает случайную координату в диапазоне включительно.
static int entity_random_between(int min, int max) { // Используется для размещения существ на карте.
    return min + rand() % (max - min + 1); // Возвращает случайное значение от min до max.
} // Завершает выбор случайного числа.

// Увеличивает базовую характеристику с каждым следующим этажом.
static int entity_scale_stat(int base_value, int floor_depth) { // Применяет множитель глубины этажа к характеристике.
    double multiplier = 1.0; // Начинает расчёт с базового множителя первого этажа.
    for (int floor = 1; floor < floor_depth; floor++) { // Повторяет умножение для каждого этажа после первого.
        multiplier *= ENTITY_LEVEL_MULTIPLIER; // Повышает множитель на заданный коэффициент.
    } // Завершает расчёт коэффициента глубины.
    int scaled_value = (int)(base_value * multiplier); // Переводит масштабированную характеристику в целое число.
    return scaled_value > 0 ? scaled_value : 1; // Не позволяет характеристике стать меньше единицы.
} // Завершает масштабирование характеристики.

// Создаёт одну сущность и задаёт ей характеристики по типу и глубине.
static Entity entity_create(EntityType type, int x, int y, int floor_depth) { // Возвращает полностью заполненную структуру Entity.
    Entity entity = {0}; // Обнуляет все поля сущности перед настройкой.
    entity.type = type; // Сохраняет категорию нового объекта.
    entity.x = x; // Сохраняет координату X объекта.
    entity.y = y; // Сохраняет координату Y объекта.
    entity.is_alive = 1; // Помечает объект живым и активным на карте.
    switch (type) { // Выбирает символ и характеристики по виду объекта.
        case ENT_TREE: // Настраивает добываемое дерево.
            entity.symbol = TREE_CELL; // Показывает дерево символом T.
            entity.hp = entity_scale_stat(TREE_BASE_HP, floor_depth); // Масштабирует прочность дерева по этажу.
            entity.max_hp = entity.hp; // Сохраняет исходную прочность дерева.
            entity.drop_item_id = 1; // Назначает древесину с ID 1 из каталога предметов.
            break; // Завершает настройку дерева.
        case ENT_ROCK: // Настраивает добываемый камень.
            entity.symbol = ROCK_CELL; // Показывает камень символом R.
            entity.hp = entity_scale_stat(ROCK_BASE_HP, floor_depth); // Масштабирует прочность камня по этажу.
            entity.max_hp = entity.hp; // Сохраняет исходную прочность камня.
            entity.drop_item_id = 2; // Назначает камень с ID 2 из каталога предметов.
            break; // Завершает настройку камня.
        case ENT_HEAL: // Настраивает одноразовый целебный объект.
            entity.symbol = '+'; // Показывает аптечку или куст символом +.
            entity.heal_hp = HEAL_HP_AMOUNT; // Задаёт восстановление здоровья.
            entity.heal_stamina = HEAL_STAMINA_AMOUNT; // Задаёт восстановление выносливости.
            break; // Завершает настройку целебного объекта.
        case ENT_MONSTER: // Настраивает обычного монстра.
            entity.symbol = 'M'; // Показывает монстра символом M.
            entity.hp = entity_scale_stat(MONSTER_BASE_HP, floor_depth); // Масштабирует здоровье монстра по этажу.
            entity.max_hp = entity.hp; // Сохраняет исходное здоровье монстра.
            entity.attack = entity_scale_stat(MONSTER_BASE_ATTACK, floor_depth); // Масштабирует атаку монстра по этажу.
            entity.defense = entity_scale_stat(MONSTER_BASE_DEFENSE, floor_depth); // Масштабирует защиту монстра по этажу.
            entity.gold_reward = entity_scale_stat(MONSTER_BASE_GOLD, floor_depth); // Масштабирует награду монстра по этажу.
            break; // Завершает настройку монстра.
        case ENT_CHEST: // Настраивает сундук варианта 9.
            entity.symbol = 'C'; // Показывает закрытый сундук символом C.
            break; // Завершает настройку сундука.
        case ENT_MIMIC: // Настраивает мимика как монстра на три этажа глубже.
            entity.symbol = 'M'; // Показывает раскрытого мимика символом M.
            entity.hp = entity_scale_stat(MONSTER_BASE_HP, floor_depth + 3); // Масштабирует здоровье как на этажах глубже.
            entity.max_hp = entity.hp; // Сохраняет исходное здоровье мимика.
            entity.attack = entity_scale_stat(MONSTER_BASE_ATTACK, floor_depth + 3); // Масштабирует атаку мимика как на этажах глубже.
            entity.defense = entity_scale_stat(MONSTER_BASE_DEFENSE, floor_depth + 3); // Масштабирует защиту мимика как на этажах глубже.
            entity.gold_reward = entity_scale_stat(MONSTER_BASE_GOLD, floor_depth + 3); // Масштабирует награду мимика как на этажах глубже.
            break; // Завершает настройку мимика.
        default: // Обрабатывает неизвестный тип сущности.
            entity.is_alive = 0; // Помечает неподдерживаемый объект неактивным.
            break; // Завершает обработку неизвестного типа.
    } // Завершает настройку объекта.
    return entity; // Возвращает заполненную сущность.
} // Завершает создание одной сущности.

// Превращает открываемый сундук в усиленного мимика.
void entity_reveal_mimic(Entity *entity, int floor_depth) { // Меняет тип и характеристики существующей сущности.
    if (entity == NULL) return; // Игнорирует пустой указатель.
    int x = entity->x; // Сохраняет прежнюю координату X сундука.
    int y = entity->y; // Сохраняет прежнюю координату Y сундука.
    *entity = entity_create(ENT_MIMIC, x, y, floor_depth + 3); // Создаёт мимика так, будто он на три этажа глубже.
} // Завершает превращение сундука в мимика.

// Находит случайную свободную клетку внутри стен, не занятую стартовой точкой.
static int entity_find_free_cell(char **cells, int width, int height, int player_x, int player_y, int *free_x, int *free_y) { // Заполняет координаты свободной клетки.
    int attempts = width * height; // Ограничивает число случайных попыток размером карты.
    for (int attempt = 0; attempt < attempts; attempt++) { // Ищет свободное место без бесконечного цикла.
        int x = entity_random_between(BORDER_SIZE, width - BORDER_SIZE - 1); // Выбирает столбец внутри внешней стены.
        int y = entity_random_between(BORDER_SIZE, height - BORDER_SIZE - 1); // Выбирает строку внутри внешней стены.
        if (x == player_x && y == player_y) continue; // Не размещает объект на начальной клетке игрока.
        if (cells[y][x] != FLOOR_CELL) continue; // Пропускает стены, препятствия, лестницы и уже занятые клетки.
        *free_x = x; // Сохраняет координату X свободного места.
        *free_y = y; // Сохраняет координату Y свободного места.
        return 1; // Сообщает, что место найдено.
    } // Завершает ограниченный поиск свободной клетки.
    return 0; // Сообщает, что подходящей клетки не нашлось.
} // Завершает поиск места для сущности.

// Размещает один новый объект и добавляет его в массив сущностей.
static void entity_spawn(Entity *entities, int *entity_count, char **cells, int width, int height, int player_x, int player_y, EntityType type, int floor_depth) { // Добавляет сущность, если доступно место.
    int x; // Хранит найденную координату X.
    int y; // Хранит найденную координату Y.
    if (!entity_find_free_cell(cells, width, height, player_x, player_y, &x, &y)) return; // Пропускает появление, если все клетки заняты.
    Entity entity = entity_create(type, x, y, floor_depth); // Создаёт сущность с параметрами этажа.
    entities[*entity_count] = entity; // Записывает объект в следующий элемент динамического массива.
    (*entity_count)++; // Увеличивает число созданных сущностей.
    cells[y][x] = entity.symbol; // Отмечает присутствие объекта символом на карте.
} // Завершает размещение нового объекта.

// Создаёт ресурсы, монстров, целебные объекты и сундук для текущего этажа.
Entity *entity_generate_for_floor(char **cells, int width, int height, int floor_depth, int player_x, int player_y, int *entity_count) { // Возвращает динамический массив объектов.
    if (entity_count == NULL) return NULL; // Требует адрес, куда записать число созданных объектов.
    *entity_count = 0; // Обнуляет выходное число перед началом генерации.
    if (cells == NULL || width <= 0 || height <= 0 || floor_depth <= 0) return NULL; // Проверяет входные данные генератора.
    int resource_count = 0; // Считает деревья и камни, уже размещённые генератором карты.
    for (int y = 0; y < height; y++) { // Перебирает все строки карты для поиска ресурсов.
        for (int x = 0; x < width; x++) { // Перебирает все клетки текущей строки.
            if (cells[y][x] == TREE_CELL || cells[y][x] == ROCK_CELL) resource_count++; // Учитывает каждое дерево и камень.
        } // Завершает просмотр строки.
    } // Завершает подсчёт ресурсов на карте.
    int monster_count = width * height * MONSTER_SPAWN_PERCENT / PERCENT_SCALE; // Рассчитывает число монстров по площади этажа.
    if (monster_count < 1) monster_count = 1; // Гарантирует хотя бы одного монстра на небольшом этаже.
    int capacity = resource_count + monster_count + HEAL_ENTITIES_PER_FLOOR + CHESTS_PER_FLOOR; // Вычисляет максимальное число сущностей массива.
    Entity *entities = calloc((size_t)capacity, sizeof(*entities)); // Выделяет и обнуляет динамический массив сущностей.
    if (entities == NULL) return NULL; // Сообщает вызывающему коду об ошибке выделения памяти.
    for (int y = 0; y < height; y++) { // Повторно перебирает карту, чтобы создать сущности ресурсов.
        for (int x = 0; x < width; x++) { // Проверяет клетки текущей строки.
            EntityType type; // Подготавливает тип найденного ресурса.
            if (cells[y][x] == TREE_CELL) type = ENT_TREE; // Связывает символ T с сущностью дерева.
            else if (cells[y][x] == ROCK_CELL) type = ENT_ROCK; // Связывает символ R с сущностью камня.
            else continue; // Пропускает клетки, которые не являются ресурсами.
            entities[*entity_count] = entity_create(type, x, y, floor_depth); // Создаёт сущность ресурса с прочностью для этого этажа.
            (*entity_count)++; // Учитывает добавленный ресурс.
        } // Завершает создание ресурсов в строке.
    } // Завершает создание сущностей всех ресурсов.
    for (int index = 0; index < monster_count; index++) entity_spawn(entities, entity_count, cells, width, height, player_x, player_y, ENT_MONSTER, floor_depth); // Размещает рассчитанное число монстров.
    for (int index = 0; index < HEAL_ENTITIES_PER_FLOOR; index++) entity_spawn(entities, entity_count, cells, width, height, player_x, player_y, ENT_HEAL, floor_depth); // Размещает целебные объекты.
    for (int index = 0; index < CHESTS_PER_FLOOR; index++) entity_spawn(entities, entity_count, cells, width, height, player_x, player_y, ENT_CHEST, floor_depth); // Размещает сундуки для варианта 9.
    return entities; // Передаёт вызывающему коду массив и число созданных сущностей.
} // Завершает генерацию массива этажа.

// Освобождает динамический массив сущностей и обнуляет адрес вызывающей переменной.
void entity_array_free(Entity **entities) { // Принимает адрес указателя на массив.
    if (entities == NULL || *entities == NULL) return; // Ничего не делает для пустого массива.
    void *address = (void *)*entities; // Сохраняет адрес массива для отладочного сообщения.
    free(*entities); // Освобождает динамический массив сущностей.
    *entities = NULL; // Обнуляет указатель, предотвращая повторное освобождение.
    printf("Память массива сущностей по адресу %p освобождена\n", address); // Печатает требуемое сообщение с адресом.
} // Завершает освобождение массива сущностей.
