/* object_rows.c: the drawing order of the objects: a list for each row of the map, so that who stands lower is drawn
   over who stands higher. An object knows the one before and the one after it in its row's list. */
#include <string.h>

#include "field/field_objects.h"

static u8 number_of(const FieldObject *object) { return (u8)(object - field_objects); }
static u8 *head_of(int row) { return &row_first[row - OBJECT_ROW_FIRST]; }

/* Keep the four-line rows fixed to the map. Basing them on screen_y lets a one-line camera pan
   change which of two stationary neighbours is in front. Use the same signed place as ObjectScreenPlace. */
static s16 row_of(const FieldObject *object)
{
    return (s16)object->y >> 6;
}

/*
 * @routine C0:A98A ObjectRowLeave
 * WHAT IT DOES: Takes an object out of the list of its row. One that is in no list is left as it is.
 */
void ObjectRowLeave(FieldObject *object)
{
    if (object->row == NO_ROW) {
        return;
    }
    if (object->before == NO_OBJECT) {
        *head_of(object->row) = object->after;
    } else {
        field_objects[object->before].after = object->after;
    }
    if (object->after != NO_OBJECT) {
        field_objects[object->after].before = object->before;
    }
    object->before = object->after = NO_OBJECT;
    object->row = NO_ROW;
}

/*
 * @routine C0:A9CD ObjectRowEnter
 * WHAT IT DOES: Puts an object at the head of the list of the row it stands in. One that is in a list already stays
 *   there.
 */
void ObjectRowEnter(FieldObject *object)
{
    u8 number = number_of(object);
    u8 *head;

    if (object->row != NO_ROW) {
        return;
    }
    object->row = row_of(object);
    head = head_of(object->row);
    object->before = NO_OBJECT;
    object->after = *head;
    if (*head != NO_OBJECT) {
        field_objects[*head].before = number;
    }
    *head = number;
}

/*
 * @routine C0:B204 ObjectListsClear
 * WHAT IT DOES: Empties the drawing lists: no row has an object and no object has a neighbour.
 */
void ObjectListsClear(void)
{
    memset(row_first, NO_OBJECT, sizeof row_first);
    for (unsigned n = 0; n < FIELD_OBJECTS; n++) {
        field_objects[n].before = field_objects[n].after = NO_OBJECT;
        field_objects[n].row = NO_ROW;
    }
}
