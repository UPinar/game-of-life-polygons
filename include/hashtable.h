#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "cell.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
  Cell_t**  m_cellArray;
  size_t    m_size;
  size_t    m_capacity;
} HashTable_t;

HashTable_t*  HashTable_Create      (size_t capacity);
void          HashTable_Destroy     (HashTable_t* p_hashTable);
bool          HashTable_InsertCell  (HashTable_t* p_hashTable, Cell_t* p_cell);
Cell_t*       HashTable_FindCell    (const HashTable_t* p_hashTable, const Cell_t* p_cell);
void          HashTable_Clear       (HashTable_t* p_hashTable);

#endif
