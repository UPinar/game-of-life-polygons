#include "raylib.h"

#undef PI
#define PI 3.14159265358979323846

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "hashtable.h"

#define SCREEN_WIDTH    1920
#define SCREEN_HEIGHT   1080
#define SCREEN_FPS      60

#define CAMERA_ZOOM       4.0f

#define CAMERA_ZOOM_STEP  1.25f
#define CAMERA_ZOOM_MIN   0.1f
#define CAMERA_ZOOM_MAX   16.0f

#define FRAMES_PER_GENERATION_MAX 64

#define SPAWN_AREA_HEIGHT 120

#define HASHTABLE_INITIAL_CAPACITY ((size_t)1 << 18)

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define SYMMETRY_LOG_EVERY  30

typedef struct {
  bool m_mirrorLR;
  bool m_mirrorUD;
  bool m_rot90;
} Symmetry_t;

static Symmetry_t CheckSymmetry(const HashTable_t* p_hashTable)
{
  Symmetry_t result = { false, false, false };
  if (!p_hashTable || !p_hashTable->m_cellArray || p_hashTable->m_size == 0)
    return result;

  int32_t minX = INT32_MAX, maxX = INT32_MIN;
  int32_t minY = INT32_MAX, maxY = INT32_MIN;
  Cell_t* p_cell;
  for (size_t i = 0; i < p_hashTable->m_capacity; ++i)
  {
    p_cell = p_hashTable->m_cellArray[i];
    if (!p_cell)
      continue;
    minX = MIN(minX, p_cell->m_x);
    maxX = MAX(maxX, p_cell->m_x);
    minY = MIN(minY, p_cell->m_y);
    maxY = MAX(maxY, p_cell->m_y);
  }

  int64_t sumX = (int64_t)minX + maxX;
  int64_t sumY = (int64_t)minY + maxY;
  result.m_mirrorLR = true;
  result.m_mirrorUD = true;
  result.m_rot90 = (maxX - minX == maxY - minY) && ((sumX + sumY) % 2 == 0);

  for (size_t i = 0; i < p_hashTable->m_capacity; ++i)
  {
    p_cell = p_hashTable->m_cellArray[i];
    if (!p_cell)
      continue;

    if (result.m_mirrorLR &&
        !HashTable_FindCell(p_hashTable, &(Cell_t){(int32_t)(sumX - p_cell->m_x), p_cell->m_y}))
      result.m_mirrorLR = false;

    if (result.m_mirrorUD &&
        !HashTable_FindCell(p_hashTable, &(Cell_t){p_cell->m_x, (int32_t)(sumY - p_cell->m_y)}))
      result.m_mirrorUD = false;

    if (result.m_rot90 &&
        !HashTable_FindCell(p_hashTable, &(Cell_t){(int32_t)((sumX + sumY) / 2 - p_cell->m_y),
                                                   (int32_t)((sumY - sumX) / 2 + p_cell->m_x)}))
      result.m_rot90 = false;

    if (!result.m_mirrorLR && !result.m_mirrorUD && !result.m_rot90)
      break;
  }

  return result;
}

static void PrintSymmetry(uint32_t generation, const HashTable_t* p_hashTable)
{
  Symmetry_t sym = CheckSymmetry(p_hashTable);
  printf("gen %u: cells %zu, mirror-LR %s, mirror-UD %s, rot90 %s\n",
         generation, p_hashTable->m_size,
         sym.m_mirrorLR ? "yes" : "no",
         sym.m_mirrorUD ? "yes" : "no",
         sym.m_rot90 ? "yes" : "no");
  fflush(stdout);
}

void DrawCells(const HashTable_t* p_hashTable)
{
  if (!p_hashTable || !p_hashTable->m_cellArray)
    return;

  Cell_t* p_cell;
  for (size_t i = 0; i < p_hashTable->m_capacity; ++i)
  {
    p_cell = p_hashTable->m_cellArray[i];
    if (p_cell)
      DrawPixel(p_cell->m_x * 2, p_cell->m_y * 2, (Color){34, 197, 94, 255});
  }
}

bool IsInsidePolygon(int32_t x, int32_t y, int32_t sides, int32_t radius, double rotation)
{
  double angle = atan2(y, x) - rotation;
  double dist = sqrt(x * x + y * y);

  double sectorAngle = 2.0 * PI / sides;
  angle = fmod(angle + 10.0 * PI, sectorAngle);

  double edgeDist = radius * cos(PI / sides) / cos(angle - PI / sides);

  return dist <= edgeDist + 1e-9;
}

void CreatePolygon(HashTable_t* p_hashTable, int32_t centerX, int32_t centerY,
                   int32_t sides, double rotation)
{
  Cell_t* newCell;
  int32_t radius = SPAWN_AREA_HEIGHT / 2;

  for (int32_t x = -radius; x <= radius; ++x)
  {
    for (int32_t y = -radius; y <= radius; ++y)
    {
      if (IsInsidePolygon(x, y, sides, radius, rotation))
      {
        newCell = (Cell_t*)malloc(sizeof(Cell_t));
        if (!newCell) continue;

        newCell->m_x = centerX + x;
        newCell->m_y = centerY + y;
        if (!HashTable_InsertCell(p_hashTable, newCell))
          free(newCell);
      }
    }
  }
}

static const struct { int32_t sides; double rotation; } polygonConfigs[] = {
  {   4, -PI / 4.0 },
  {   5, -PI / 2.0 },
  {   6,  0.0      },
  {   8,  0.0      },
  {  10, -PI / 2.0 },
  {  12,  0.0      },
  {  15, -PI / 2.0 },
  {  20,  0.0      },
  {  36,  0.0      },
  { 120,  0.0      },
};

static const int keyMap[] = {
  KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE,
  KEY_SIX, KEY_SEVEN, KEY_EIGHT, KEY_NINE, KEY_ZERO
};

void UpdateKeyPressedActions(HashTable_t* p_hashTable, int32_t centerX, int32_t centerY)
{
  for (int i = 0; i < 10; ++i)
  {
    if (IsKeyDown(keyMap[i]))
    {
      HashTable_Clear(p_hashTable);
      CreatePolygon(p_hashTable, centerX, centerY,
                    polygonConfigs[i].sides, polygonConfigs[i].rotation);
    }
  }
}

void UpdateNextFrameCells(HashTable_t** pp_hashTable)
{
  HashTable_t* p_oldHashTable = *pp_hashTable;
  HashTable_t* p_newHashTable = HashTable_Create(p_oldHashTable->m_capacity);
  if (!p_newHashTable) return;

  Cell_t* p_currentCell             = NULL;
  int32_t candidateX                = 0;
  int32_t candidateY                = 0;
  Cell_t* p_newCell                 = NULL;
  uint8_t liveNeighbors             = 0;
  bool is_cell_alive                = false;

  for (size_t i = 0; i < p_oldHashTable->m_capacity; ++i)
  {
    p_currentCell = p_oldHashTable->m_cellArray[i];
    if (p_currentCell)
    {
      for (int dx = -1; dx <= 1; ++dx)
      {
        for (int dy = -1; dy <= 1; ++dy)
        {
          candidateX = p_currentCell->m_x + dx;
          candidateY = p_currentCell->m_y + dy;

          liveNeighbors = 0;
          for (int ddx = -1; ddx <= 1; ++ddx)
          {
            for (int ddy = -1; ddy <= 1; ++ddy)
            {
              if (ddx == 0 && ddy == 0)
                continue;

              if (HashTable_FindCell(p_oldHashTable, &(Cell_t){candidateX + ddx, candidateY + ddy}))
                liveNeighbors++;
            }
          }

          is_cell_alive = HashTable_FindCell(p_oldHashTable, &(Cell_t){candidateX, candidateY}) != NULL;

          if (  (is_cell_alive && (liveNeighbors == 2 || liveNeighbors == 3)) ||
                (!is_cell_alive && liveNeighbors == 3))
          {
            p_newCell = (Cell_t*)malloc(sizeof(Cell_t));
            if (!p_newCell)
              continue;
            p_newCell->m_x = candidateX;
            p_newCell->m_y = candidateY;
            if (!HashTable_InsertCell(p_newHashTable, p_newCell))
              free(p_newCell);
          }
        }
      }
    }
  }

  HashTable_Destroy(p_oldHashTable);
  *pp_hashTable = p_newHashTable;
}

#define LIFE_MAX_PERIOD 600

static uint64_t StateHash(const HashTable_t* p_hashTable)
{
  uint64_t sum = 0;
  Cell_t* p_cell;
  for (size_t i = 0; i < p_hashTable->m_capacity; ++i)
  {
    p_cell = p_hashTable->m_cellArray[i];
    if (!p_cell)
      continue;
    uint64_t z = ((uint64_t)(uint32_t)p_cell->m_x << 32) | (uint32_t)p_cell->m_y;
    z += 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    sum += z ^ (z >> 31);
  }
  return sum;
}

typedef struct {
  uint32_t m_settledAt;
  uint32_t m_period;
  size_t   m_cells;
} Life_t;

static Life_t MeasureLife(HashTable_t** pp_hashTable, uint32_t maxGenerations)
{
  Life_t life = { UINT32_MAX, 0, 0 };
  uint64_t* p_history = (uint64_t*)malloc(((size_t)maxGenerations + 1) * sizeof(uint64_t));
  if (!p_history)
    return life;

  for (uint32_t gen = 0; gen <= maxGenerations; ++gen)
  {
    p_history[gen] = StateHash(*pp_hashTable);
    for (uint32_t back = 1; back <= gen && back <= LIFE_MAX_PERIOD; ++back)
    {
      if (p_history[gen - back] == p_history[gen])
      {
        life.m_settledAt = gen - back;
        life.m_period = back;
        life.m_cells = (*pp_hashTable)->m_size;
        free(p_history);
        return life;
      }
    }
    if (gen < maxGenerations)
      UpdateNextFrameCells(pp_hashTable);
  }

  life.m_cells = (*pp_hashTable)->m_size;
  free(p_history);
  return life;
}

static void PrintLife(const char* p_label, const Life_t* p_life)
{
  if (p_life->m_period == 0)
    printf("%s: no repeat within the limit, %zu cells at the end\n", p_label, p_life->m_cells);
  else if (p_life->m_cells == 0)
    printf("%s: died out at gen %u\n", p_label, p_life->m_settledAt);
  else
    printf("%s: settled at gen %u, period %u, %zu cells\n",
           p_label, p_life->m_settledAt, p_life->m_period, p_life->m_cells);
}

static uint32_t NextRandom(uint32_t* p_state)
{
  uint32_t x = *p_state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return *p_state = x;
}

static void CreateSymmetricSoup(HashTable_t* p_hashTable, int32_t centerX, int32_t centerY,
                                int32_t half, uint32_t seed)
{
  uint32_t state = seed * 2654435761u + 1u;
  if (state == 0)
    state = 1;

  for (int32_t x = 0; x <= half; ++x)
  {
    for (int32_t y = 0; y <= x; ++y)
    {
      if (NextRandom(&state) & 1u)
        continue;

      const int32_t images[8][2] = {
        { x,  y}, {-x,  y}, { x, -y}, {-x, -y},
        { y,  x}, {-y,  x}, { y, -x}, {-y, -x}
      };
      for (int k = 0; k < 8; ++k)
      {
        int32_t cx = centerX + images[k][0];
        int32_t cy = centerY + images[k][1];
        if (HashTable_FindCell(p_hashTable, &(Cell_t){cx, cy}))
          continue;
        Cell_t* p_cell = (Cell_t*)malloc(sizeof(Cell_t));
        if (!p_cell)
          continue;
        p_cell->m_x = cx;
        p_cell->m_y = cy;
        if (!HashTable_InsertCell(p_hashTable, p_cell))
          free(p_cell);
      }
    }
  }
}

static bool IsFullySymmetric(const HashTable_t* p_hashTable)
{
  if (p_hashTable->m_size == 0)
    return true;
  Symmetry_t sym = CheckSymmetry(p_hashTable);
  return sym.m_mirrorLR && sym.m_mirrorUD && sym.m_rot90;
}

#define SEARCH_TOP 10

static int RunSearch(uint32_t soups, int32_t half, uint32_t maxGenerations)
{
  struct { uint32_t m_seed; Life_t m_life; } best[SEARCH_TOP];
  size_t bestCount = 0;
  uint32_t died = 0, noRepeat = 0, broken = 0;

  for (uint32_t seed = 1; seed <= soups; ++seed)
  {
    HashTable_t* p_hashTable = HashTable_Create(HASHTABLE_INITIAL_CAPACITY);
    if (!p_hashTable)
      return -1;

    CreateSymmetricSoup(p_hashTable, 0, 0, half, seed);
    if (!IsFullySymmetric(p_hashTable))
      broken++;

    Life_t life = MeasureLife(&p_hashTable, maxGenerations);
    if (!IsFullySymmetric(p_hashTable))
      broken++;

    if (life.m_period == 0)
    {
      noRepeat++;
      printf("seed %u: no repeat within %u gens (%zu cells) - likely gliders flying away\n",
             seed, maxGenerations, life.m_cells);
    }
    else
    {
      if (life.m_cells == 0)
        died++;
      size_t pos = bestCount;
      while (pos > 0 && best[pos - 1].m_life.m_settledAt < life.m_settledAt)
      {
        if (pos < SEARCH_TOP)
          best[pos] = best[pos - 1];
        pos--;
      }
      if (pos < SEARCH_TOP)
      {
        best[pos].m_seed = seed;
        best[pos].m_life = life;
        if (bestCount < SEARCH_TOP)
          bestCount++;
      }
    }
    HashTable_Destroy(p_hashTable);
  }

  printf("\n%u soups, size %d x %d: %u died out, %u no repeat, %u symmetry breaks\n",
         soups, 2 * half + 1, 2 * half + 1, died, noRepeat, broken);
  printf("longest to settle:\n");
  char label[32];
  for (size_t i = 0; i < bestCount; ++i)
  {
    snprintf(label, sizeof(label), "  seed %u", best[i].m_seed);
    PrintLife(label, &best[i].m_life);
  }
  return 0;
}

static int RunHeadless(int keyDigit, uint32_t generations)
{
  if (keyDigit < 0 || keyDigit > 9)
  {
    fprintf(stderr, "--headless: the key must be a digit 0-9\n");
    return 1;
  }
  int index = (keyDigit == 0) ? 9 : keyDigit - 1;

  HashTable_t* p_hashTable = HashTable_Create(HASHTABLE_INITIAL_CAPACITY);
  if (!p_hashTable)
    return -1;

  CreatePolygon(p_hashTable, SCREEN_WIDTH / 8, SCREEN_HEIGHT / 8,
                polygonConfigs[index].sides, polygonConfigs[index].rotation);

  for (uint32_t generation = 0; generation <= generations; ++generation)
  {
    if (generation % SYMMETRY_LOG_EVERY == 0)
      PrintSymmetry(generation, p_hashTable);
    UpdateNextFrameCells(&p_hashTable);
  }
  HashTable_Destroy(p_hashTable);

  p_hashTable = HashTable_Create(HASHTABLE_INITIAL_CAPACITY);
  if (!p_hashTable)
    return -1;
  CreatePolygon(p_hashTable, SCREEN_WIDTH / 8, SCREEN_HEIGHT / 8,
                polygonConfigs[index].sides, polygonConfigs[index].rotation);
  Life_t life = MeasureLife(&p_hashTable, generations);
  PrintLife("life", &life);

  HashTable_Destroy(p_hashTable);
  return 0;
}

int main(int argc, char** argv)
{
  if (argc == 4 && strcmp(argv[1], "--headless") == 0)
    return RunHeadless(atoi(argv[2]), (uint32_t)strtoul(argv[3], NULL, 10));
  if (argc == 5 && strcmp(argv[1], "--search") == 0)
    return RunSearch((uint32_t)strtoul(argv[2], NULL, 10), atoi(argv[3]),
                     (uint32_t)strtoul(argv[4], NULL, 10));

  uint32_t startSeed = 0;
  int32_t startHalf = 0;
  if (argc == 4 && strcmp(argv[1], "--seed") == 0)
  {
    startSeed = (uint32_t)strtoul(argv[2], NULL, 10);
    startHalf = atoi(argv[3]);
  }

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Game of Life");
  SetWindowMonitor(0);
  SetTargetFPS(SCREEN_FPS);
  ToggleBorderlessWindowed();
  DisableCursor();

  HashTable_t* p_hashTable = HashTable_Create(HASHTABLE_INITIAL_CAPACITY);
  if (!p_hashTable)
  {
    CloseWindow();
    return -1;
  }
  if (startSeed != 0)
    CreateSymmetricSoup(p_hashTable, SCREEN_WIDTH / 8, SCREEN_HEIGHT / 8, startHalf, startSeed);

  Camera2D camera = { 0 };
  camera.zoom = CAMERA_ZOOM;
  camera.offset = (Vector2){SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f};
  camera.target = (Vector2){SCREEN_WIDTH / 4.0f, SCREEN_HEIGHT / 4.0f};

  size_t currentHashTableSize     = 0;
  size_t lastHashTableSize        = 0;
  uint8_t sameHashSizeFrameCount  = 0;
  bool autoRepeat                 = false;
  int lastKeyPressed              = -1;
  uint32_t generation             = 0;

  const int32_t centerX = SCREEN_WIDTH / 8;
  const int32_t centerY = SCREEN_HEIGHT / 8;

  uint32_t framesPerGeneration = 1;
  uint32_t frameCount          = 0;
  bool paused                  = false;

  uint64_t seedHistory[LIFE_MAX_PERIOD];
  uint32_t seedHistoryCount = 0;
  bool seedSettled          = false;

  while (!WindowShouldClose())
  {
    if (IsKeyPressed(KEY_DOWN))
      framesPerGeneration = MIN(framesPerGeneration * 2, FRAMES_PER_GENERATION_MAX);
    if (IsKeyPressed(KEY_UP))
      framesPerGeneration = MAX(framesPerGeneration / 2, 1);
    if (IsKeyPressed(KEY_SPACE))
      paused = !paused;

    bool step = !paused && (++frameCount % framesPerGeneration == 0);
    autoRepeat = false;
    if (step)
    {
      UpdateNextFrameCells(&p_hashTable);
      generation++;

      currentHashTableSize = p_hashTable->m_size;
      size_t diff = currentHashTableSize > lastHashTableSize
        ? currentHashTableSize - lastHashTableSize
        : lastHashTableSize - currentHashTableSize;
      if (diff <= 50)
        sameHashSizeFrameCount++;
      else
        sameHashSizeFrameCount = 0;
      lastHashTableSize = currentHashTableSize;
      autoRepeat = (sameHashSizeFrameCount >= 10);

      if (startSeed != 0 && lastKeyPressed == -1)
      {
        uint64_t hash = StateHash(p_hashTable);
        uint32_t stored = MIN(seedHistoryCount, (uint32_t)LIFE_MAX_PERIOD);
        for (uint32_t i = 0; i < stored && !seedSettled; ++i)
          seedSettled = (seedHistory[i] == hash);
        seedHistory[seedHistoryCount % LIFE_MAX_PERIOD] = hash;
        seedHistoryCount++;
      }
    }

    for (int i = 0; i < 10; ++i)
    {
      if (IsKeyPressed(keyMap[i]))
      {
        lastKeyPressed = keyMap[i];
        generation = 0;
      }
    }

    float zoomSteps = GetMouseWheelMove();
    if (IsKeyPressed(KEY_MINUS))
      zoomSteps -= 1.0f;
    if (IsKeyPressed(KEY_EQUAL))
      zoomSteps += 1.0f;
    if (zoomSteps != 0.0f)
      camera.zoom = MIN(MAX(camera.zoom * powf(CAMERA_ZOOM_STEP, zoomSteps), CAMERA_ZOOM_MIN), CAMERA_ZOOM_MAX);

    if (autoRepeat && lastKeyPressed != -1)
    {
      for (int i = 0; i < 10; ++i)
      {
        if (lastKeyPressed == keyMap[i])
        {
          CreatePolygon(p_hashTable, centerX, centerY,
                        polygonConfigs[i].sides, polygonConfigs[i].rotation);
          sameHashSizeFrameCount = 0;
          lastHashTableSize = p_hashTable->m_size;
          autoRepeat = false;
          break;
        }
      }
    }
    else if (seedSettled && lastKeyPressed == -1)
    {
      CreateSymmetricSoup(p_hashTable, centerX, centerY, startHalf, startSeed);
      sameHashSizeFrameCount = 0;
      lastHashTableSize = p_hashTable->m_size;
      seedHistoryCount = 0;
      seedSettled = false;
    }
    else
    {
      UpdateKeyPressedActions(p_hashTable, centerX, centerY);
    }

    if (step && lastKeyPressed != -1 && generation % SYMMETRY_LOG_EVERY == 0)
      PrintSymmetry(generation, p_hashTable);

    BeginDrawing();
    ClearBackground((Color){0, 1, 0, 255});

    BeginMode2D(camera);
    DrawCells(p_hashTable);
    EndMode2D();

    DrawFPS(10, 10);
    EndDrawing();
  }

  HashTable_Destroy(p_hashTable);
  CloseWindow();
  return 0;
}
