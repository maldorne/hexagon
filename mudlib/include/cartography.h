
#define CARTOGRAPHY_HANDLER "/lib/handlers/cartography"

// Default viewport size for the map view, in grid slots. Each location takes
// one slot, with the slot between two of them holding the exit glyph (so a
// 15x15 grid carries about 8x8 locations in the worst case).
#define CART_DEFAULT_WIDTH   15
#define CART_DEFAULT_HEIGHT  15

// How far from the viewer the map reaches, in coordinate steps. The viewer sits
// at the centre of the viewport and every step outward costs two slots (the
// location and the link drawn to it), so half the grid holds this many
// locations. What is drawn has to be resident, so the cleaner warms a wider
// radius than this one (see CLEANER_RADIUS).
#define CART_MAP_REACH       ((CART_DEFAULT_WIDTH / 2) / 2)

// Semantic types stored in `locations[y][x]`. Renderers map these to glyphs
// (ASCII), colours, icons, JSON keys — whatever the consuming UI needs.

#define CART_EMPTY              0   // nothing here

// What a location is. Ordered roughly by priority: when one qualifies for
// several types, the highest-priority one wins
// (see _classify_room in cartography.c).
#define CART_ROOM               1   // plain room, no markers
#define CART_UP_ROOM            3   // has an `up` exit (stairs / climb)
#define CART_DOWN_ROOM          4   // has a `down` exit
#define CART_COAST_ROOM         5   // borders water / sea
#define CART_WATER_ROOM        13   // water itself, swum, not walked
#define CART_BRIDGE_ROOM       14   // a bridge over water, walked and swum
#define CART_QUEST_ROOM         6   // open quest available here
#define CART_FINISH_QUEST_ROOM  7   // quest waiting to be turned in here
#define CART_ADVENTURER_ROOM    8   // a friendly group member is here
#define CART_GUARD_ROOM         9   // friendly guard is here
#define CART_ENEMY_ROOM        10   // hostile to the viewer is here
#define CART_MAZE_ROOM         11   // ghost standing in for a maze
#define CART_HOME_ROOM         12   // a dwelling (a location with a home
                                    // component); drawn with a house glyph
                                    // location reached from a normal room;
                                    // renderers paint it as '?' and never
                                    // explore further from here

// Service locations, drawn with their own glyph (see CART_*_GLYPH below).
#define CART_GUILD_ROOM         30   // guild or guild entrance
#define CART_JOB_ROOM           31   // job or job entrance
#define CART_TEMPLE_ROOM        32   // temple
#define CART_CHEST_ROOM         33   // guild chest (vault component)
#define CART_SHOP_ROOM          34   // shop
#define CART_PUB_ROOM           35   // pub
#define CART_POST_ROOM          36   // post office
#define CART_LIBRARY_ROOM       37   // library
#define CART_SMITHY_ROOM        38   // blacksmith
#define CART_STABLES_ROOM       39   // mount shop
#define CART_JAIL_ROOM          40   // jail or fines
#define CART_SERVICE_FIRST     CART_GUILD_ROOM
#define CART_SERVICE_LAST      CART_JAIL_ROOM

// The link drawn between two locations. The renderer paints
// the corresponding line glyph: '|', '---', '/' or '\'.
#define CART_VERTICAL_EXIT     20
#define CART_HORIZONTAL_EXIT   21
#define CART_SLASH_EXIT        22
#define CART_BACKSLASH_EXIT    23

// Door variants of the exit segments: a door on an exit is drawn by crossing
// the segment glyph (a bar with a crossbar), not by marking the room. Each
// mirrors the plain segment above but the exit is a door / gate.
#define CART_VERTICAL_DOOR     24
#define CART_HORIZONTAL_DOOR   25
#define CART_SLASH_DOOR        26
#define CART_BACKSLASH_DOOR    27

// Glyphs a door segment paints (a crossed exit): the exit's own line stays long
// and a short stroke crosses it. Horizontal door '+', vertical door a single-line
// cross (U+253C ┼, same light weight as '+'). A diagonal door keeps its slant:
// a '/' exit becomes U+233F ⌿ (slash + short bar), a '\' exit U+2340 ⍀
// (backslash + short bar). Used by every renderer; '+' degrades cleanly on 8-bit
// terminals, the box-drawing / APL glyphs fall back to bytes.
#define CART_DOOR_GLYPH_H        "+"
#define CART_DOOR_GLYPH_V        (chr(226) + chr(148) + chr(188))
#define CART_DOOR_GLYPH_SLASH    (chr(226) + chr(140) + chr(191))
#define CART_DOOR_GLYPH_BSLASH   (chr(226) + chr(141) + chr(128))

// A house / home room is drawn with U+2302 (⌂) so dwellings stand out from
// plain rooms. Ascii renderers fall back to the bytes; still legible.
#define CART_HOME_GLYPH     (chr(226) + chr(140) + chr(130))

// Glyphs of the service locations, all single-column; the house glyph above
// is the lowest-priority one.
#define CART_GUILD_GLYPH     (chr(226) + chr(140) + chr(152))   // ⌘
#define CART_JOB_GLYPH       (chr(194) + chr(182))   // ¶
#define CART_TEMPLE_GLYPH    (chr(206) + chr(169))   // Ω
#define CART_CHEST_GLYPH     (chr(226) + chr(138) + chr(158))   // ⊞
#define CART_SHOP_GLYPH      (chr(194) + chr(162))   // ¢
#define CART_PUB_GLYPH       (chr(226) + chr(153) + chr(170))   // ♪
#define CART_POST_GLYPH      (chr(226) + chr(138) + chr(160))   // ⊠
#define CART_LIBRARY_GLYPH   (chr(226) + chr(137) + chr(163))   // ≣
#define CART_SMITHY_GLYPH    (chr(198) + chr(146))   // ƒ
#define CART_STABLES_GLYPH   (chr(226) + chr(136) + chr(169))   // ∩
#define CART_JAIL_GLYPH      "#"   // #
// The compact map draws every plain room as "#", so a jail takes another
// glyph there (U+0126, bars).
#define CART_JAIL_COMPACT_GLYPH (chr(196) + chr(166))   // Ħ
