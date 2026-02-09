#include <cstdint>
#include <stdio.h>

// Building a Tile

enum TileType : uint8_t {
 TILE_FLOOR,
 TILE_WALL,
 TILE_DOOR,
 TILE_CHEST,
 TILE_TYPE_COUNT
};

enum TileFlags : uint8_t {
 FLAG_NONE = 0,
 FLAG_CAN_PASS = 1 << 0,
 FLAG_USABLE = 1 << 1,
 FLAG_CAN_BE_DESTROYED = 1 << 2
};

// States
/*
 TILE_FLOOR -> null   It does not have any state
 TILE_WALL -> null
 TILE_DOOR -> state.door   DoorState
 TILE_CHEST -> state.chest  ChestState
*/

// nullptr - undestructible
struct BuildDestrState {
 int8_t hp; 
};

struct DoorState {
 bool is_open;
 BuildDestrState destruction;
};

struct ChestState {
 bool is_open;
 BuildDestrState destruction;
};


struct Tile {
    TileType type;  // type logically defines flags and states
//  uint8_t flags;  // what the tail can theoretically do
    union {   	    // what is happening with the tile right now
        DoorState door;
        ChestState chest;
    } state;
};


// Building tile functions

// what we can do with tile
struct TileFunctions {
 bool (*can_pass)(const Tile*);
 bool (*can_attack)(const Tile*);
 void (*attack)(Tile*);
};

// Function Table
/*----------------------------------------*/
bool wall_can_pass(const Tile* tile) {
 return false;
}

bool wall_can_attack(const Tile* tile) {
 return false;
}

void wall_attack(Tile* tile) {
}
/*----------------------------------------*/
bool floor_can_pass(const Tile* tile) {
 return true;
}

bool floor_can_attack(const Tile* tile) {
 return false;
}

void floor_attack(Tile* tile) {
}
/*----------------------------------------*/
bool door_can_pass(const Tile* tile) {
 if (tile->state.door.is_open)
        return true;

    // door is broken
    if (tile->state.door.destruction.hp <= 0)
        return true;

 return false;
}

bool door_can_attack(const Tile* tile) {
    // it is destructable but not broken
    if (tile->state.door.destruction.hp > 0)
        return true;

    return false;
}

// call only after can_attack()
void door_attack(Tile* tile) {
 tile->state.door.destruction.hp -= 1;
}
/*----------------------------------------*/
bool chest_can_pass(const Tile* tile) {
 // chest is broken
    if (tile->state.chest.destruction.hp <= 0)
        return true;

    return false;
}

bool chest_can_attack(const Tile* tile) {
 // it is destructable but not broken
 if (tile->state.chest.destruction.hp > 0)
        return true;

    return false;
}

// call only after can_attack()
void chest_attack(Tile* tile) {
 tile->state.chest.destruction.hp -= 1;
}
/*----------------------------------------*/

// store for tile functions with tile type indenxing
TileFunctions tile_funcs[TILE_TYPE_COUNT] = {
 /* TYPE_FLOOR */ { floor_can_pass, floor_can_attack, floor_attack },
 /* TYPE_WALL  */ { wall_can_pass, wall_can_attack, wall_attack },
 /* TYPE_DOOR  */ { door_can_pass, door_can_attack, door_attack },
 /* TYPE_CHEST */ { chest_can_pass, chest_can_attack, chest_attack }
};

// API for tile functions
inline bool can_pass_tile(const Tile* t) {
    return tile_funcs[t->type].can_pass(t);
}

inline bool can_attack_tile(const Tile* t) {
    return tile_funcs[t->type].can_attack(t);
}

inline void attack_tile(Tile* t) {
    return tile_funcs[t->type].attack(t);
}


// Make Tiles functions
Tile make_wall_tile() {
    Tile t{};
    t.type = TILE_WALL;
    // Wall has not a state. Do not refer to the Wall state.

    return t;
}

Tile make_floor_tile() {
    Tile t{};
    t.type = TILE_FLOOR;
    // Floor has not a state. Do not refer to the Floor state.

    return t;
}

Tile make_door_tile() {     // add parameters if you need to control is_open and hp
//    static BuildDestrState door_destr { 4 };

    Tile t{};
    t.type = TILE_DOOR;
    t.state.door.is_open = false;
    t.state.door.destruction.hp = 4;     // should a BuildDestrState var be init?
                                                // couse destruction is a pointer, but idk where to
    return t;
}

Tile make_chest_tile() {
    Tile t{};
    t.type = TILE_CHEST;
    t.state.chest.is_open = false;
    t.state.chest.destruction.hp = 2;

    return t;
}


// Building a tiles Map

struct Map {
    int width;      // runtime values                                                                                           
    int height;     // karta budet ili kvadrat ili pryamougolnic
    Tile* tiles;    // ptr to a dynamic array [wight * height]
};

// Map functions
Map* make_filled_map(int w, int h, Tile filler = make_floor_tile()) {
    if (w <= 0 || h <= 0) return nullptr;

    Map* map = new Map {};
    map->width = w;
    map->height = h;
    map->tiles = new Tile[w*h]; // eto massiv structur, no vnutri structur poka tolko musor.
                                // t.e. eti taili ne validni dlya obrabotki
    for (int i = 0; i < w*h; ++i)   // so it need to initialize map
        map->tiles[i] = filler;

    return map;
}

void delete_map(Map* map) {
    delete[] map->tiles;
    delete map;
}

Tile* get_tile(Map* map, int x, int y) {
    if (x < 0 || y < 0) return nullptr;
    if (x >= map->width || y >= map->height) return nullptr;

    // mojno poluchit adress, no v structure mojet bit musor
    return &map->tiles[y * map->width + x];
}


// Building Player

struct Player {
    int x;
    int y;
};

// Player functions
// player and map/tiles must be initialized
// every player action has its own hotkey

// false - move is failed, true - success
bool move_player(Player* p, Map* map, int dx, int dy) {     // ukazat raznicu otnositelno igroka.
                                                            // -1;0 - l, +1;0 - r, 0;-1 - d, 0;1 - u
    int new_x = p->x + dx;
    int new_y = p->y + dy;

    Tile* t = get_tile(map, new_x, new_y);
    if (!t) return false;                     // esti li adress/videlina li pamyat? should output warning log
                                              // net proverki na musor v structure taila
    if (can_pass_tile(t)) {                   // type is passable? should output warning log
        p->x = new_x;
        p->y = new_y;
        return true;
    };

    if (can_attack_tile(t)) {   // vremenno, poka ne zdelayu ataku 4erez A + Movement
        attack_tile(t);
        return true;
    }

    return false;
}

bool player_attack(Player* p, Map* map, int dx, int dy) {
    int new_x = p->x + dx;
    int new_y = p->y + dy;

    Tile* t = get_tile(map, new_x, new_y);
    if (!t) return false;
    
    if (can_attack_tile(t)) {
        attack_tile(t);
        return true;
    }

    return false;
}


// Building Game Loop

// true - there was some event, false - there was not
bool game_tick(Player* p, Map* map, char input) {
    switch (input) {    // nujno potom dopolnit
                        // najatie - moving na 1 tail, otjatie, najatie - moving again 
        case 'j': move_player(p, map, -1, 0); return true;
        case 'l': move_player(p, map, 1, 0); return true;
        case 'i': move_player(p, map, 0, -1); return true;
        case 'k': move_player(p, map, 0, 1); return true;
        default: return false;
    }
    // nujno realizovat ataku 4erez zajatie A + najatie moving hotkey ()
}

// Bilding Rendering

char tile_to_char(const Tile* t) {
    switch (t->type) {
        case TILE_WALL: return 'W';
        case TILE_FLOOR: return '.';
        case TILE_DOOR:
            return (t->state.door.destruction.hp > 0) ? 'D' : '0';
        case TILE_CHEST:
            return (t->state.chest.destruction.hp > 0) ? 'C' : '0';
        default: return '?';
    }
}

void render_frame(Player* p, Map* map) {
    uint16_t player_tile_idx;    // chtobi ne initializirovat postoyanno
    player_tile_idx = (p->y * map->width + p->x);

    printf("\033[H\033[J");

    for (uint16_t i = 0; i < (map->width * map->height); ++i) {
        if (i % map->width == 0) printf("\n");
        if (i == player_tile_idx) {
            printf("@");
            continue;
        }
        printf("%c", tile_to_char(&map->tiles[i]));
    }

    printf("\n\n");
}

int main() {
    Map* map = make_filled_map(25, 25);   // map filled floor
    if (!map) {
        printf("Error: Map has't been created.");
        return 1;
    }

    Player p {2, 3};

    render_frame(&p, map);   // starting frame  

    printf("Movement: J - left, L - right, I - up, K - down\nAttack: Movement hotkey to destroyable objects\n\n");

    char inputt;
    while(true) {
        scanf(" %c", &inputt);
        if (game_tick(&p, map, inputt)) {
            render_frame(&p, map);
        }
    }

    delete_map(map);

    return 0;
}


