// made by tools\gen_newrooms.py from the stock exe: do not edit by hand
// worlds 2 to 8; bit n = room n. first / second = the room is there on that visit; closed = no new enemies
typedef struct { unsigned long long first, second, closed; } NthRoomRow;
#define NTH_ROOM_COUNT 203
#define NTH_CLOSED_COUNT 33
// closed 2:01  the Flyer
// closed 2:02  event enemies (mode 6), event enemies (mode 7)
// closed 2:14  event enemies (mode 7)
// closed 2:20  event enemies (mode 6)
// closed 2:22  event enemies (mode 7)
// closed 2:23  Walter, event enemies (mode 6)
// closed 3:13  Walter
// closed 3:14  Walter
// closed 3:15  Walter
// closed 3:19  Walter
// closed 4:05  the Flyer
// closed 4:09  the Flyer
// closed 4:10  the Flyer
// closed 4:16  the Flyer
// closed 4:18  the Flyer
// closed 4:20  the Flyer
// closed 4:25  the Flyer
// closed 4:27  the Flyer
// closed 4:30  the Flyer
// closed 4:31  Walter
// closed 4:33  Walter, event enemies (mode 6)
// closed 4:35  event enemies (mode 7)
// closed 5:03  event enemies (mode 6)
// closed 5:07  event enemies (mode 6)
// closed 5:18  event enemies (mode 6)
// closed 6:01  event enemies (mode 3)
// closed 6:24  event enemies (mode 3)
// closed 7:04  event enemies (mode 1)
// closed 7:31  event enemies (mode 6)
// closed 8:06  event enemies (mode 7)
// closed 8:11  Walter
// closed 8:16  Walter
// closed 8:19  Walter
static const NthRoomRow kNthRooms[7] = {
    { 0x0000003FFFFFEULL, 0x0000003FFFFFEULL, 0x0000000D04006ULL },  // world 2
    { 0x0000001FFFFFEULL, 0x0000001FFFFFEULL, 0x000000008E000ULL },  // world 3
    { 0x00FFFFFFFFFFEULL, 0x00FFFFFFFFFFEULL, 0x0000ACA150620ULL },  // world 4
    { 0x000001FFFFFFEULL, 0x000001FFFFFFEULL, 0x0000000040088ULL },  // world 5
    { 0x0000001FFFFFEULL, 0x0000001FFFFFEULL, 0x0000001000002ULL },  // world 6
    { 0x00007FFFFFFFEULL, 0x00007FFFFFFFEULL, 0x0000080000010ULL },  // world 7
    { 0x0000003FFFFFEULL, 0x0000003FFFFFEULL, 0x0000000090840ULL },  // world 8
};
