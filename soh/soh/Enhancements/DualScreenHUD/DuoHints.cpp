// Duo build: hint text for the tiered hint system. See DuoHints.h.
//
// EXPERIMENTAL (duo-0.7.0): first pass, written from general knowledge of Ocarina of Time and checked against
// SoH's own randomizer logic files (location_access/*.cpp) for age, time of day and item requirements. Every
// hint still needs testing in game. Hints describe the vanilla (non-Master-Quest) layouts. Directions such as
// "left" or "right" are given as you first walk into the area.
#include "DuoHints.h"

#include <unordered_map>

namespace {

struct Entry {
    RandomizerCheck rc;
    DuoHint hint;
};

// clang-format off
const Entry kHints[] = {
    // ---------------------------------------------------------------------------------------------------------
    // Kokiri Forest
    { RC_KF_KOKIRI_SWORD_CHEST, {
        "Only someone small can get to this one.",
        "As a child, look along the edges of the village for a low hole in a wall that you can crawl through.",
        "As a child, crawl through the small hole at the edge of the village. It leads to a short maze with a "
        "boulder that rolls around it. Wait for the boulder to pass, follow the path to the end and open the "
        "chest." } },
    { RC_KF_STORMS_GROTTO_CHEST, {
        "Bad weather opens the way.",
        "It is near the entrance to the Lost Woods. You need the Song of Storms.",
        "Climb up to the ledge in front of the Lost Woods entrance and play the Song of Storms there. A hole "
        "opens in the ground. Drop in and open the chest." } },
    { RC_KF_GS_KNOW_IT_ALL_HOUSE, {
        "It only comes out at night, and only for a child.",
        "Check the outside walls of the Know-It-All Brothers' house after dark.",
        "As a child at night, walk around the Know-It-All Brothers' house. The Gold Skulltula is on the back "
        "wall. Hit it with your sword or Slingshot, then pick up the token." } },
    { RC_KF_GS_HOUSE_OF_TWINS, {
        "Adult, night time, and high up.",
        "Look up at the walls of the House of Twins after dark as an adult.",
        "As an adult at night, the Gold Skulltula is high on the wall of the House of Twins. Use the Hookshot "
        "to kill it and pull the token to you." } },
    { RC_KF_GS_BEAN_PATCH, {
        "Something lives under the soft soil.",
        "Find the patch of soft soil in the village. Bugs scare Gold Skulltulas out of soil.",
        "Catch some bugs in a bottle (lift rocks or cut grass to find them). Stand on the soft soil patch in "
        "Kokiri Forest and release them. A Gold Skulltula crawls out; kill it and take the token." } },
    { RC_KF_LINKS_HOUSE_COW, {
        "A farm sends you a present.",
        "Win a race at Lon Lon Ranch as an adult, after Epona is yours. Then check your house.",
        "As an adult with Epona, beat Malon's obstacle course record at Lon Lon Ranch. A cow is delivered to "
        "your house in Kokiri Forest. Go inside and play Epona's Song next to it." } },
    { RC_KF_MIDOS_TOP_LEFT_CHEST, {
        "Mido keeps his treasure at home.",
        "Go into Mido's house.",
        "Mido's house has four chests, one in each corner of the room. Open them all." } },
    { RC_KF_MIDOS_TOP_RIGHT_CHEST, {
        "Mido keeps his treasure at home.",
        "Go into Mido's house.",
        "Mido's house has four chests, one in each corner of the room. Open them all." } },
    { RC_KF_MIDOS_BOTTOM_LEFT_CHEST, {
        "Mido keeps his treasure at home.",
        "Go into Mido's house.",
        "Mido's house has four chests, one in each corner of the room. Open them all." } },
    { RC_KF_MIDOS_BOTTOM_RIGHT_CHEST, {
        "Mido keeps his treasure at home.",
        "Go into Mido's house.",
        "Mido's house has four chests, one in each corner of the room. Open them all." } },

    // ---------------------------------------------------------------------------------------------------------
    // Lost Woods
    { RC_LW_GIFT_FROM_SARIA, {
        "Someone wants to say goodbye.",
        "Leave Kokiri Forest the usual way, across the long wooden bridge.",
        "Walk out of Kokiri Forest over the bridge toward Hyrule Field. Saria is waiting on the bridge and "
        "gives you this as you pass." } },
    { RC_LW_SKULL_KID, {
        "A song you already know makes a new friend. Child only.",
        "A Skull Kid sits on a tree stump in the Lost Woods, close to the entrance. You need Saria's Song.",
        "As a child, find the Skull Kid sitting on a stump in the clearings near the Lost Woods entrance. "
        "Stand in front of him and play Saria's Song." } },
    { RC_LW_OCARINA_MEMORY_GAME, {
        "A test of memory, with music. Child only.",
        "Two Skull Kids play flutes on stumps in a clearing near the Lost Woods entrance. Bring your ocarina.",
        "As a child, find the clearing with two flute-playing Skull Kids on stumps. Talk to them and play back "
        "each tune they play. The tunes get longer; get through all the rounds to win." } },
    { RC_LW_TARGET_IN_WOODS, {
        "A test of aim. Child only.",
        "One clearing near the Lost Woods entrance has a target. Bring the Slingshot.",
        "As a child with the Slingshot, find the round target in the Lost Woods clearings. Aim with first "
        "person view and hit the very centre. Keep trying until the prize appears." } },
    { RC_LW_NEAR_SHORTCUTS_GROTTO_CHEST, {
        "There is a hole under something you can destroy.",
        "Look in the clearing that has the shortcuts to Goron City and Zora's River. You need explosives or "
        "the Megaton Hammer.",
        "In the Lost Woods clearing with the tunnel to Goron City and the pool that leads to Zora's River, "
        "find the rock that can be broken. Blow it up (or smash it) and drop into the hole underneath." } },
    { RC_LW_DEKU_SCRUB_GROTTO_FRONT, {
        "Hidden under a rock, on the way to the meadow.",
        "Follow the path past Mido toward the Sacred Forest Meadow. You need explosives or the Hammer.",
        "Go past Mido's spot on the way to the Sacred Forest Meadow. Look for a rock you can blow up; a grotto "
        "is underneath. Inside, walk up to the scrubs, stun them, and talk to them to buy." } },
    { RC_LW_DEKU_SCRUB_GROTTO_REAR, {
        "Hidden under a rock, on the way to the meadow.",
        "Follow the path past Mido toward the Sacred Forest Meadow. You need explosives or the Hammer.",
        "Go past Mido's spot on the way to the Sacred Forest Meadow. Look for a rock you can blow up; a grotto "
        "is underneath. Inside, walk up to the scrubs, stun them, and talk to them to buy." } },
    { RC_LW_DEKU_SCRUB_NEAR_BRIDGE, {
        "Look down, not up. Child only.",
        "The scrub hides in the low area under the bridge in the first clearing of the woods.",
        "As a child, drop down into the area beneath the bridge in the Lost Woods. Approach the scrub, stun it "
        "(a reflected nut or a Deku Nut works) and talk to it to buy." } },
    { RC_LW_DEKU_SCRUB_NEAR_DEKU_THEATER_LEFT, {
        "Two scrubs guard the path to the meadow. Child only.",
        "Look near the Deku Theater, on the way to the Sacred Forest Meadow.",
        "As a child, go past Mido toward the meadow. Two scrubs pop up near the theater. Stun one and talk to "
        "it to buy." } },
    { RC_LW_DEKU_SCRUB_NEAR_DEKU_THEATER_RIGHT, {
        "Two scrubs guard the path to the meadow. Child only.",
        "Look near the Deku Theater, on the way to the Sacred Forest Meadow.",
        "As a child, go past Mido toward the meadow. Two scrubs pop up near the theater. Stun one and talk to "
        "it to buy." } },
    { RC_DEKU_THEATER_SKULL_MASK, {
        "An audience wants to see a scary face.",
        "Visit the Deku Theater in the Lost Woods while wearing a mask.",
        "Enter the Deku Theater (a hole near the path to the Sacred Forest Meadow) wearing the Skull Mask, and "
        "talk to the scrubs on stage." } },
    { RC_DEKU_THEATER_MASK_OF_TRUTH, {
        "An audience wants to see the face of truth.",
        "Visit the Deku Theater in the Lost Woods while wearing a mask.",
        "Enter the Deku Theater (a hole near the path to the Sacred Forest Meadow) wearing the Mask of Truth, "
        "and talk to the scrubs on stage." } },
    { RC_LW_GS_BEAN_PATCH_NEAR_BRIDGE, {
        "Something lives under the soft soil.",
        "There is a soil patch in the first clearing of the Lost Woods. Bring bugs in a bottle.",
        "Release bugs from a bottle on the soft soil in the first Lost Woods clearing. Kill the Gold Skulltula "
        "that crawls out and take the token." } },
    { RC_LW_GS_BEAN_PATCH_NEAR_THEATER, {
        "Something lives under the soft soil.",
        "There is a soil patch near the Deku Theater. Bring bugs in a bottle.",
        "Release bugs from a bottle on the soft soil near the Deku Theater. Kill the Gold Skulltula that "
        "crawls out and take the token." } },
    { RC_LW_GS_ABOVE_THEATER, {
        "Adult, night time, and out of reach without help from a plant.",
        "Plant a magic bean near the Deku Theater as a child. Come back as an adult at night.",
        "As a child, plant a magic bean in the soil near the Deku Theater. As an adult at night, ride the "
        "bean's flying platform up to the Gold Skulltula above the theater, kill it and take the token." } },
    { RC_LW_TRADE_COJIRO, {
        "Someone in the woods misses this blue cucco.",
        "Take Cojiro to a young man resting in the Lost Woods, as an adult.",
        "As an adult, carry Cojiro into the Lost Woods and find the man sitting in the clearings near the "
        "entrance. Show him Cojiro." } },

    // ---------------------------------------------------------------------------------------------------------
    // Sacred Forest Meadow
    { RC_SFM_WOLFOS_GROTTO_CHEST, {
        "A hidden hole, and a fight inside.",
        "Bomb the ground near the start of the meadow, before the maze. Be ready for two Wolfos.",
        "In the first part of the Sacred Forest Meadow, the ground hides a grotto. Use a bomb (or the Hammer) "
        "on the hidden spot. Inside, defeat both Wolfos; the chest appears when they are gone." } },
    { RC_SFM_DEKU_SCRUB_GROTTO_FRONT, {
        "A song of weather opens the ground.",
        "Look in the meadow's upper area, by the Gossip Stone. You need the Song of Storms.",
        "Play the Song of Storms near the Gossip Stone in the Sacred Forest Meadow. Drop into the hole that "
        "opens, stun the scrubs and talk to them to buy." } },
    { RC_SFM_DEKU_SCRUB_GROTTO_REAR, {
        "A song of weather opens the ground.",
        "Look in the meadow's upper area, by the Gossip Stone. You need the Song of Storms.",
        "Play the Song of Storms near the Gossip Stone in the Sacred Forest Meadow. Drop into the hole that "
        "opens, stun the scrubs and talk to them to buy." } },
    { RC_SFM_GS, {
        "Adult, at night, and high up.",
        "Look at the walls near the Forest Temple end of the meadow after dark. Hookshot range.",
        "As an adult at night, the Gold Skulltula is on a wall near the far end of the meadow. Hookshot it to "
        "kill it and pull in the token." } },

    // ---------------------------------------------------------------------------------------------------------
    // Hyrule Field
    { RC_HF_OCARINA_OF_TIME_ITEM, {
        "A princess leaves you something on her way out.",
        "Have all three spiritual stones, then head toward the Hyrule Castle Town drawbridge.",
        "With the Kokiri Emerald, Goron Ruby and Zora Sapphire, walk to the Castle Town drawbridge in Hyrule "
        "Field. After the cutscene, swim into the moat and pick up the item that fell in." } },
    { RC_HF_OPEN_GROTTO_CHEST, {
        "This hole is not hidden at all.",
        "Look for an open hole in the ground in Hyrule Field. No bombs needed.",
        "Search the field for a hole that is already open (it looks like a dark circle in the grass). Drop in "
        "and open the chest." } },
    { RC_HF_NEAR_MARKET_GROTTO_CHEST, {
        "Under a rock that can be blown up.",
        "Search near the Castle Town drawbridge. You need explosives or the Hammer.",
        "Close to the Castle Town drawbridge, find the rock that can be destroyed. Blow it up (or smash it) "
        "and drop into the grotto underneath to find the chest." } },
    { RC_HF_SOUTHEAST_GROTTO_CHEST, {
        "Under a rock that can be blown up.",
        "Search the southeast part of the field. You need explosives or the Hammer.",
        "In the southeast part of Hyrule Field, find the rock that can be destroyed. Blow it up (or smash it) "
        "and drop into the grotto underneath to find the chest." } },
    { RC_HF_TEKTITE_GROTTO_FREESTANDING_POH, {
        "A hidden hole, and the prize is underwater.",
        "The grotto is hidden; bomb the right spot. You need the Golden Scale or Iron Boots.",
        "Find the hidden grotto with the Stone of Agony (it buzzes) and open it with a bomb. Inside, past the "
        "Tektites, the item is at the bottom of a deep pool. Dive with the Golden Scale or sink with the Iron "
        "Boots." } },
    { RC_HF_GS_NEAR_KAK_GROTTO, {
        "A hidden hole with a big spider inside.",
        "Bomb a hidden spot near the stairs up to Kakariko. Bring the Boomerang or Hookshot.",
        "Near the stairs to Kakariko Village, bomb the hidden grotto open. Inside, defeat the big Skulltula; "
        "the Gold Skulltula is high up behind it. Use the Boomerang or Hookshot to kill it and get the token." } },
    { RC_HF_GS_COW_GROTTO, {
        "A hidden hole, and webs block the way.",
        "This grotto holds a cow. Inside, burn the web to reach the Skulltula. Bring a fire source and the "
        "Boomerang or Hookshot.",
        "Open the hidden grotto (a child can bomb it; an adult needs the Hammer to break the rock on top). "
        "Burn the web with a Deku Stick lit on a torch, Din's Fire or Fire Arrows. The Gold Skulltula is "
        "behind; grab its token with the Boomerang or Hookshot." } },
    { RC_HF_COW_GROTTO_COW, {
        "A hidden hole, webs, and a cow that likes music.",
        "Inside the grotto, burn the web to reach the cow. You need Epona's Song.",
        "Open the hidden grotto (child: bombs; adult: Hammer). Burn the web with fire, walk up to the cow and "
        "play Epona's Song." } },
    { RC_HF_DEKU_SCRUB_GROTTO, {
        "A hidden hole inside a fenced area.",
        "Look inside the fenced-off area of Hyrule Field. Bombs open the hidden grotto.",
        "Inside the fenced area of the field, bomb the hidden grotto open. Talk to the scrub inside (stun it "
        "first) to buy. The Stone of Agony helps find the spot." } },

    // ---------------------------------------------------------------------------------------------------------
    // Market and Castle
    { RC_MARKET_SHOOTING_GALLERY_REWARD, {
        "A test of aim. Child only.",
        "Play the Castle Town shooting gallery with the Slingshot.",
        "As a child with the Slingshot, pay to play the shooting gallery in Castle Town. Hit every target in "
        "one round to win." } },
    { RC_MARKET_LOST_DOG, {
        "A girl in town misses her pet. Child, at night.",
        "At night, find the dog that runs around in the back alley of Castle Town.",
        "As a child at night, search the Castle Town back alley for the white dog called Richard (it follows "
        "you when you get close). Lead it to the woman in the house in the alley." } },
    { RC_MARKET_BOMBCHU_BOWLING_FIRST_PRIZE, {
        "A game of throwing mice.",
        "Play Bombchu Bowling in Castle Town. You need a Bomb Bag to be allowed in.",
        "Pay to play Bombchu Bowling and hit the targets in the alley with the Bombchus you are given. The "
        "prizes change as you win them." } },
    { RC_MARKET_BOMBCHU_BOWLING_SECOND_PRIZE, {
        "A game of throwing mice.",
        "Play Bombchu Bowling in Castle Town. You need a Bomb Bag to be allowed in.",
        "Pay to play Bombchu Bowling and hit the targets in the alley with the Bombchus you are given. The "
        "prizes change as you win them." } },
    { RC_MARKET_TREASURE_CHEST_GAME_REWARD, {
        "Pure luck, unless you can see the truth.",
        "Play the Treasure Chest Shop game at night. The Lens of Truth helps a lot.",
        "Pay to play at the Treasure Chest Shop. In each room, pick one of two chests; a key lets you go on. "
        "Use the Lens of Truth to see inside the chests and always pick the right one." } },
    { RC_MARKET_10_BIG_POES, {
        "A collector of ghosts.",
        "Catch Big Poes in Hyrule Field on horseback as an adult, and sell them at the shop by the Castle Town "
        "gate.",
        "As an adult riding Epona, find Big Poes in Hyrule Field, shoot them with arrows and catch them in "
        "bottles. Sell them to the ghost shop man near the Castle Town entrance. Ten sold earns the reward." } },
    { RC_MARKET_GS_GUARD_HOUSE, {
        "Something hides inside a crate. Child only.",
        "Look in the guard's house by the Castle Town entrance.",
        "As a child, go into the guard house next to the Castle Town gate. Break the crates (roll into them); "
        "a Gold Skulltula is behind one." } },
    { RC_HC_MALON_EGG, {
        "A farm girl waits for her father.",
        "Talk to Malon outside Hyrule Castle as a child.",
        "As a child, go to Hyrule Castle in the daytime and talk to Malon near the vines." } },
    { RC_HC_ZELDAS_LETTER, {
        "Sneak in to meet the princess.",
        "Get into the castle courtyard as a child without being spotted.",
        "As a child, wake Talon with the Chicken (Weird Egg), push the crates to the water, climb the vines, "
        "go through the drain pipe and sneak past the guards in the courtyard to Zelda." } },
    { RC_HC_GS_TREE, {
        "Shake a tree. Child only.",
        "Roll into the trees around the castle grounds.",
        "As a child, roll into the lone tree near the castle moat. A Gold Skulltula drops out; kill it and "
        "take the token." } },
    { RC_HC_GS_STORMS_GROTTO, {
        "Bad weather, a hidden wall, and a spider.",
        "Play the Song of Storms near the tree outside the castle. Inside, break a cracked wall.",
        "As a child, play the Song of Storms by the lone tree near the castle. In the grotto, blow up the "
        "cracked wall. The Gold Skulltula is behind; grab the token with the Boomerang or Hookshot." } },

    // ---------------------------------------------------------------------------------------------------------
    // Lon Lon Ranch
    { RC_LLR_TALONS_CHICKENS, {
        "Find the right cuccos. Child, daytime.",
        "Play Talon's cucco game in the ranch house after he has come home from the castle.",
        "As a child in the daytime, pay Talon in the ranch house to play. Pick up the three special cuccos "
        "among all the others and throw them to him before time runs out." } },
    { RC_LLR_FREESTANDING_POH, {
        "A tight squeeze inside a building. Child only.",
        "Look in the shed behind the ranch house. You need to move boxes and crawl.",
        "As a child, enter the shed at the ranch. Move the crates away and crawl through the small gap at the "
        "back to reach the item." } },
    { RC_LLR_GS_TREE, {
        "Shake a tree. Child only.",
        "Roll into the trees around the ranch.",
        "As a child, roll into the trees near the ranch's outer wall until a Gold Skulltula falls out. Kill it "
        "and take the token." } },
    { RC_LLR_GS_RAIN_SHED, {
        "Child, at night.",
        "Look at the wall of the shed near the corral after dark.",
        "As a child at night, the Gold Skulltula is on the wall of the small shed. Hit it and take the token." } },
    { RC_LLR_GS_HOUSE_WINDOW, {
        "Child, at night, high on a building.",
        "Look up at the ranch house after dark. Boomerang or Hookshot.",
        "As a child at night, the Gold Skulltula is high on the ranch house wall near a window. Use the "
        "Boomerang to kill it and bring back the token." } },
    { RC_LLR_GS_BACK_WALL, {
        "Child, at night, on the outer wall.",
        "Look along the ranch's outer wall after dark. Boomerang or Hookshot.",
        "As a child at night, follow the ranch's outer wall to the back. The Gold Skulltula is on it; use the "
        "Boomerang to kill it and fetch the token." } },
    { RC_LLR_DEKU_SCRUB_GROTTO_LEFT, {
        "A hole hidden among the ranch's grass. Child only.",
        "Look inside the ranch near the trees. The grotto is open to a child.",
        "As a child, find the grotto near the trees inside the ranch. Inside, stun the scrubs and talk to them "
        "to buy." } },
    { RC_LLR_DEKU_SCRUB_GROTTO_CENTER, {
        "A hole hidden among the ranch's grass. Child only.",
        "Look inside the ranch near the trees. The grotto is open to a child.",
        "As a child, find the grotto near the trees inside the ranch. Inside, stun the scrubs and talk to them "
        "to buy." } },
    { RC_LLR_DEKU_SCRUB_GROTTO_RIGHT, {
        "A hole hidden among the ranch's grass. Child only.",
        "Look inside the ranch near the trees. The grotto is open to a child.",
        "As a child, find the grotto near the trees inside the ranch. Inside, stun the scrubs and talk to them "
        "to buy." } },

    // ---------------------------------------------------------------------------------------------------------
    // Kakariko Village and Graveyard
    { RC_KAK_ANJU_AS_CHILD, {
        "A lady is allergic to her birds.",
        "Catch Anju's escaped cuccos as a child in the daytime and throw them back into the pen.",
        "As a child in the daytime, find all of Anju's loose cuccos around Kakariko (one is behind a fence you "
        "have to climb, one is in a crate) and toss them into the pen near her." } },
    { RC_KAK_ANJU_AS_ADULT, {
        "The cucco lady has something for a grown-up.",
        "Talk to Anju as an adult in the daytime.",
        "As an adult in the daytime, talk to Anju near the cucco pen in Kakariko." } },
    { RC_KAK_MAN_ON_ROOF, {
        "Someone is sitting where people should not be.",
        "Get onto the roof of Impa's house.",
        "As an adult, Hookshot onto the roof of Impa's house and talk to the man sitting there. (A child can "
        "also get there with a tricky jump from the top of the watchtower.)" } },
    { RC_KAK_IMPAS_HOUSE_FREESTANDING_POH, {
        "There is a back room no door leads to.",
        "Get into the cow's room at the back of Impa's house from outside.",
        "Reach the ledge at the back of Impa's house. As a child in the daytime, carry a cucco up high and "
        "glide over to it; as an adult, Hookshot onto Impa's roof and drop to it. Go through the opening into "
        "the back room and take the item." } },
    { RC_KAK_WINDMILL_FREESTANDING_POH, {
        "High up on the turning platform.",
        "Inside the windmill, the item is on a ledge on the far side. Boomerang (child) or a ride (adult).",
        "Child: from inside the windmill, throw the Boomerang to fetch it. Adult: ride the turning platform up "
        "and jump to the ledge with the item." } },
    { RC_KAK_OPEN_GROTTO_CHEST, {
        "This hole is not hidden.",
        "Look behind the fences near the back of the village.",
        "Kakariko has an open grotto behind a fence near the back of the village. Get behind it and drop in. "
        "Open the chest." } },
    { RC_KAK_REDEAD_GROTTO_CHEST, {
        "A hidden hole, and something frightening inside.",
        "Bomb the hidden spot near the village. Be ready to fight two ReDeads.",
        "Open the hidden grotto with a bomb. Inside, defeat both ReDeads (don't let them grab you; the Sun's "
        "Song freezes them). The chest appears when they are gone." } },
    { RC_KAK_SHOOTING_GALLERY_REWARD, {
        "A test of aim for an adult.",
        "Play the shooting gallery in Kakariko with the Bow.",
        "As an adult with the Bow, pay to play the shooting gallery in Kakariko. Hit every target in one round "
        "to win." } },
    { RC_KAK_10_GOLD_SKULLTULA_REWARD, {
        "A cursed family wants you to collect tokens.",
        "Enter the House of Skulltula in Kakariko with 10 Gold Skulltula tokens.",
        "Collect 10 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed man." } },
    { RC_KAK_20_GOLD_SKULLTULA_REWARD, {
        "A cursed family wants you to collect tokens.",
        "Enter the House of Skulltula in Kakariko with 20 tokens.",
        "Collect 20 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed child." } },
    { RC_KAK_30_GOLD_SKULLTULA_REWARD, {
        "A cursed family wants you to collect tokens.",
        "Enter the House of Skulltula in Kakariko with 30 tokens.",
        "Collect 30 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed child." } },
    { RC_KAK_40_GOLD_SKULLTULA_REWARD, {
        "A cursed family wants you to collect tokens.",
        "Enter the House of Skulltula in Kakariko with 40 tokens.",
        "Collect 40 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed child." } },
    { RC_KAK_50_GOLD_SKULLTULA_REWARD, {
        "A cursed family wants you to collect tokens.",
        "Enter the House of Skulltula in Kakariko with 50 tokens.",
        "Collect 50 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed child." } },
    { RC_KAK_GS_TREE, {
        "Shake a tree. Child, at night.",
        "Roll into the tree in the middle of Kakariko after dark.",
        "As a child at night, roll into the tree near the village centre. A Gold Skulltula drops out; kill it "
        "and take the token." } },
    { RC_KAK_GS_WATCHTOWER, {
        "Child, at night, on the tall ladder.",
        "Look at the watchtower ladder after dark. Slingshot or Boomerang from the ground.",
        "As a child at night, the Gold Skulltula is on the watchtower. Kill it from below (Slingshot), then "
        "climb up and take the token, or use the Boomerang to do both." } },
    { RC_KAK_GS_HOUSE_UNDER_CONSTRUCTION, {
        "Child, at night, on a building site.",
        "Check the walls of the house that is being built after dark.",
        "As a child at night, walk around the house under construction in Kakariko. The Gold Skulltula is on "
        "a wall. Hit it and take the token." } },
    { RC_KAK_GS_SKULLTULA_HOUSE, {
        "Child, at night, on a cursed house.",
        "Check the walls of the House of Skulltula after dark.",
        "As a child at night, the Gold Skulltula is on the side of the House of Skulltula. Hit it and take "
        "the token." } },
    { RC_KAK_GS_GUARDS_HOUSE, {
        "Child, at night, on a house.",
        "Check the walls of the guard's house after dark.",
        "As a child at night, walk around the guard's house (the one with the cucco pen near it). The Gold "
        "Skulltula is on a wall. Hit it and take the token." } },
    { RC_KAK_GS_ABOVE_IMPAS_HOUSE, {
        "Adult, at night, up high.",
        "Look above Impa's house after dark as an adult.",
        "As an adult at night, the Gold Skulltula is on the wall above Impa's house. Climb up or Hookshot it, "
        "then take the token." } },
    { RC_KAK_TRADE_POCKET_CUCCO, {
        "The cucco lady has a job for an adult.",
        "Bring her the egg she gave you after it has hatched.",
        "As an adult, Anju gives you a Pocket Egg. Wait for it to hatch (a night passes), then show the Pocket "
        "Cucco to her for this check." } },
    { RC_KAK_TRADE_ODD_MUSHROOM, {
        "An old woman brews potions.",
        "Take the Odd Mushroom to the potion shop at the back of Kakariko.",
        "As an adult, go into the back entrance of the Kakariko potion shop and give the Odd Mushroom to the "
        "old woman." } },
    { RC_KAK_IMPAS_HOUSE_COW, {
        "A cow that likes music.",
        "Go into Impa's house. You need Epona's Song.",
        "Walk into Impa's house through the front door and play Epona's Song next to the cow." } },
    { RC_GRAVEYARD_SHIELD_GRAVE_CHEST, {
        "The dead keep things in their graves. Child, at night.",
        "Pull back a gravestone in the graveyard at night.",
        "As a child at night, pull back the gravestones near the front of the graveyard. One opens a hole; drop "
        "in and open the chest." } },
    { RC_GRAVEYARD_HEART_PIECE_GRAVE_CHEST, {
        "A ghost asks for a song of the sun.",
        "Pull back a gravestone at night, then play a song inside.",
        "As a child at night, pull back the right gravestone and drop in. Inside, play the Sun's Song to make "
        "the chest appear." } },
    { RC_GRAVEYARD_ROYAL_FAMILYS_TOMB_CHEST, {
        "Light up the royal tomb.",
        "Open the royal tomb with Zelda's Lullaby, then light the torches inside.",
        "At the back of the graveyard, play Zelda's Lullaby on the Triforce mark. Inside the tomb, light the "
        "torches (Din's Fire or a lit Deku Stick) to make the chest appear." } },
    { RC_GRAVEYARD_FREESTANDING_POH, {
        "On a ledge in a high wall.",
        "Get to the item from above: as an adult on a magic bean platform, or with the Longshot.",
        "Plant a magic bean in the graveyard soil as a child. As an adult, ride the platform to the ledge in "
        "the wall, break the crate there and take the item. The Longshot also reaches it." } },
    { RC_GRAVEYARD_DAMPE_GRAVEDIGGING_TOUR, {
        "A gravekeeper digs for treasure. Child, at night.",
        "Pay Dampe for a gravedigging tour at night.",
        "As a child at night, talk to Dampe in the graveyard and pay for the tour. Point him at the soft spots "
        "of soil and keep trying until he digs up the prize." } },
    { RC_GRAVEYARD_HOOKSHOT_CHEST, {
        "Race a ghost to his treasure.",
        "As an adult, open Dampe's grave and follow his ghost through the tunnel.",
        "As an adult, pull back Dampe's gravestone (it has flowers on it) and drop in. Follow Dampe's ghost "
        "through the tunnels to the end without losing him, and open the chest there." } },
    { RC_GRAVEYARD_DAMPE_RACE_FREESTANDING_POH, {
        "Beat the ghost's time.",
        "Race Dampe's ghost again in his tomb, faster this time.",
        "As an adult, race Dampe's ghost through his tomb a second time and reach the end in under a minute. "
        "The item is waiting at the finish." } },
    { RC_GRAVEYARD_GS_WALL, {
        "Child, at night, high up.",
        "Look at the walls of the graveyard after dark. Boomerang.",
        "As a child at night, find the Gold Skulltula on the graveyard wall and use the Boomerang to kill it "
        "and bring back the token." } },
    { RC_GRAVEYARD_GS_BEAN_PATCH, {
        "Something lives under the soft soil.",
        "There is a soil patch in the graveyard. Bring bugs.",
        "Release bugs from a bottle on the graveyard's soft soil. Kill the Gold Skulltula that comes out and "
        "take the token." } },

    // ---------------------------------------------------------------------------------------------------------
    // Death Mountain Trail, Goron City, Crater
    { RC_DMT_CHEST, {
        "Behind a wall you can break.",
        "Look at the walls of the trail just above Kakariko. Explosives or the Hammer.",
        "On Death Mountain Trail, blow up the cracked wall near the start of the trail. Behind it is the "
        "chest." } },
    { RC_DMT_FREESTANDING_POH, {
        "Up on a ledge near the top.",
        "Above the entrance to Dodongo's Cavern there is a ledge.",
        "Climb the trail past Dodongo's Cavern. The item sits on a ledge above the cavern entrance; drop down "
        "to it from the path above (a child takes a little damage)." } },
    { RC_DMT_STORMS_GROTTO_CHEST, {
        "Bad weather opens the way.",
        "Near the top of the trail there is a ring of rocks. You need the Song of Storms.",
        "Near the top of Death Mountain Trail, stand in the circle of rocks and play the Song of Storms. Drop "
        "into the hole and open the chest." } },
    { RC_DMT_COW_GROTTO_COW, {
        "A hidden hole, a cow, and music.",
        "Blow up a rock near the top of the trail. You need Epona's Song.",
        "Near the top of Death Mountain Trail, break the rock that hides a grotto. Inside, play Epona's Song "
        "next to the cow." } },
    { RC_DMT_GS_NEAR_KAK, {
        "Behind a wall, at the start of the trail.",
        "Blow up the wall near the Kakariko gate and look up.",
        "Just inside Death Mountain Trail, break the bombable wall. The Gold Skulltula is above; kill it and "
        "take the token (Boomerang or Hookshot help)." } },
    { RC_DMT_GS_BEAN_PATCH, {
        "Something lives under the soft soil, behind a rock.",
        "The soil patch is near Dodongo's Cavern, under a rock you must move first.",
        "Clear the rock off the soil patch near Dodongo's Cavern (bomb it, or lift it with the Goron's "
        "Bracelet), then release bugs on the soil. "
        "Kill the Gold Skulltula that comes out." } },
    { RC_DMT_GS_ABOVE_DODONGOS_CAVERN, {
        "Adult, at night, behind something you must smash.",
        "Look above the entrance to Dodongo's Cavern after dark. Megaton Hammer.",
        "As an adult at night, smash the rock near the top of Dodongo's Cavern's entrance with the Hammer. "
        "The Gold Skulltula is behind it." } },
    { RC_DMT_GS_FALLING_ROCKS_PATH, {
        "Adult, at night, on the upper path.",
        "Climb the trail toward the summit after dark. You may need the Hammer.",
        "As an adult at night, follow the upper path where rocks fall. Smash the rock in the way with the "
        "Hammer to reach the Gold Skulltula." } },
    { RC_GC_DARUNIAS_JOY, {
        "A sad king needs cheering up. Child only.",
        "Play a happy song for Darunia in his room.",
        "As a child, open Darunia's door in Goron City with Zelda's Lullaby, then play Saria's Song to him." } },
    { RC_GC_ROLLING_GORON_AS_CHILD, {
        "Stop a rolling Goron. Child only.",
        "A Goron rolls around an upper floor of Goron City. Explosives.",
        "As a child, wait for the rolling Goron on the upper floors of Goron City and throw or drop a bomb in "
        "its path to stop it. Then talk to it." } },
    { RC_GC_ROLLING_GORON_AS_ADULT, {
        "Stop a rolling Goron. Adult.",
        "As an adult, a Goron rolls around Goron City. Explosives.",
        "As an adult, stop the rolling Goron in Goron City with a bomb or Bombchu in its path, then talk to "
        "it." } },
    { RC_GC_MEDIGORON, {
        "A big Goron sells something big.",
        "Medigoron's room is hidden behind a wall on the middle floor. Adult, with rupees.",
        "As an adult, blow up the cracked wall on the middle floor of Goron City (or use the Hammer). Inside, "
        "talk to Medigoron and pay his price." } },
    { RC_GC_MAZE_LEFT_CHEST, {
        "Deep in the rock maze, behind something very hard.",
        "Use the Megaton Hammer or the Silver Gauntlets in the boulder maze.",
        "Go to the boulder maze on the top floor of Goron City. Smash (Hammer) or lift (Silver Gauntlets) the "
        "rocks blocking the left side to reach the chest." } },
    { RC_GC_MAZE_CENTER_CHEST, {
        "Inside the rock maze.",
        "Break your way through the boulder maze on the top floor. Explosives or the Hammer.",
        "In the boulder maze on the top floor of Goron City, blow up or smash the rocks around the centre to "
        "reach the chest." } },
    { RC_GC_MAZE_RIGHT_CHEST, {
        "Inside the rock maze.",
        "Break your way through the boulder maze on the top floor. Explosives or the Hammer.",
        "In the boulder maze on the top floor of Goron City, blow up or smash the rocks on the right side to "
        "reach the chest." } },
    { RC_GC_POT_FREESTANDING_POH, {
        "A spinning urn. Child, with fire.",
        "Light the torches at the bottom floor so the big urn spins, then drop a bomb in it.",
        "As a child, light the torches at the bottom of Goron City (a lit Deku Stick from Darunia's room "
        "works) to make the urn in the middle spin. Drop a bomb into it at the right time until this "
        "prize comes out." } },
    { RC_GC_GS_BOULDER_MAZE, {
        "In the rock maze, child only.",
        "Break the rocks in the boulder maze on the top floor.",
        "As a child, break the boulders in the top-floor maze of Goron City with explosives. The Gold "
        "Skulltula is in the maze." } },
    { RC_GC_GS_CENTER_PLATFORM, {
        "Adult, on the hanging platform.",
        "Look at the middle of Goron City as an adult.",
        "As an adult, the Gold Skulltula is on the platform in the centre of Goron City. Attack it and take "
        "the token." } },
    { RC_DMC_WALL_FREESTANDING_POH, {
        "In a hole in the crater wall. Hot.",
        "From the entrance to the crater, the item is in an alcove in the wall nearby.",
        "Enter Death Mountain Crater from the trail. Climb down the wall near the entrance into the alcove "
        "with the item. Wear the Goron Tunic so the heat doesn't hurt you." } },
    { RC_DMC_VOLCANO_FREESTANDING_POH, {
        "On top of the volcano in the middle.",
        "Grow a magic bean in the crater, then ride its platform as an adult.",
        "Plant a magic bean in the soil near the crater entrance as a child. As an adult, ride the platform "
        "over the lava to the item on the volcano." } },
    { RC_DMC_UPPER_GROTTO_CHEST, {
        "Under a rock that can be destroyed.",
        "Look near the crater entrance. Explosives or the Hammer.",
        "Near the upper entrance of Death Mountain Crater, blow up the rock that hides a grotto. Drop in and "
        "open the chest." } },
    { RC_DMC_GS_CRATE, {
        "Inside a crate, child only.",
        "Look for crates near the bottom of the crater.",
        "As a child, break the crates in the lower part of Death Mountain Crater. A Gold Skulltula is inside "
        "one." } },
    { RC_DMC_GS_BEAN_PATCH, {
        "Something lives under the soft soil.",
        "The crater has a soil patch near its upper entrance. Bring bugs.",
        "Release bugs from a bottle on the soft soil in Death Mountain Crater. Kill the Gold Skulltula that "
        "comes out and take the token." } },

    // ---------------------------------------------------------------------------------------------------------
    // Zora's River, Domain, Fountain
    { RC_ZR_MAGIC_BEAN_SALESMAN, {
        "A man sells something you can plant.",
        "Talk to the man near the start of Zora's River as a child.",
        "As a child, talk to the bean salesman by the entrance to Zora's River and pay his price." } },
    { RC_ZR_OPEN_GROTTO_CHEST, {
        "This hole is not hidden.",
        "Look on the high ground in Zora's River.",
        "Climb to the upper area of Zora's River. There is an open grotto on top; drop in and open the "
        "chest." } },
    { RC_ZR_NEAR_OPEN_GROTTO_FREESTANDING_POH, {
        "On a high ledge, out of reach.",
        "It's on a pillar near the open grotto. Boomerang, or a careful jump.",
        "Near the open grotto in Zora's River, the item sits on a pillar. Throw the Boomerang to fetch it, or "
        "jump over to it." } },
    { RC_ZR_NEAR_DOMAIN_FREESTANDING_POH, {
        "On a ledge near the waterfall.",
        "It's up near the entrance to Zora's Domain, on a ledge across the water.",
        "Near the waterfall at the end of Zora's River, jump across the stepping stones to the ledge (a child "
        "may need to get up from the upper path), or fetch it with the Boomerang." } },
    { RC_ZR_FROGS_OCARINA_GAME, {
        "The frogs want a full concert.",
        "Play every song for the frogs in Zora's River, then play their game. Child only.",
        "As a child, stand on the log in Zora's River and play each of your songs to the frogs. Once they have "
        "heard them all they start a note game: play the note shown by each frog that jumps." } },
    { RC_ZR_FROGS_IN_THE_RAIN, {
        "The frogs like the rain.",
        "Play the Song of Storms on the frogs' log as a child.",
        "As a child, stand on the log in Zora's River and play the Song of Storms to the frogs." } },
    { RC_ZR_GS_TREE, {
        "Shake a tree. Child only.",
        "Roll into the tree near the start of Zora's River.",
        "As a child, roll into the tree near the entrance to Zora's River. Kill the Gold Skulltula that falls "
        "and take the token." } },
    { RC_ZR_GS_LADDER, {
        "Child, at night, on a ladder.",
        "Check the ladder in Zora's River after dark.",
        "As a child at night, the Gold Skulltula is on the ladder up to the high ground. Kill it and take the "
        "token." } },
    { RC_ZR_GS_ABOVE_BRIDGE, {
        "Adult, at night, high above the bridge.",
        "Look above the bridge in Zora's River after dark. Hookshot.",
        "As an adult at night, the Gold Skulltula is on the wall above the bridge. Hookshot it and pull in the "
        "token." } },
    { RC_ZR_GS_NEAR_RAISED_GROTTOS, {
        "Adult, at night, by two hidden holes.",
        "Look near the two raised grottos in Zora's River after dark. Hookshot.",
        "As an adult at night, the Gold Skulltula is on the wall by the raised grottos. Hookshot it and pull "
        "in the token." } },
    { RC_ZD_DIVING_MINIGAME, {
        "A diving game. Child only.",
        "Play the Zora's diving game at the top of the waterfall in Zora's Domain.",
        "As a child, talk to the Zora at the top of the waterfall in Zora's Domain and pay. Collect all the "
        "rupees that drop into the water before the time is up." } },
    { RC_ZD_CHEST, {
        "Light all the torches. Child only.",
        "Light the torches around the room with a burning stick.",
        "As a child, light a Deku Stick on one of the torches in Zora's Domain and run around lighting all of "
        "the unlit torches before the stick burns out. A chest appears." } },
    { RC_ZD_KING_ZORA_THAWED, {
        "The king is frozen solid.",
        "Melt King Zora as an adult with something very cold that burns.",
        "As an adult, catch Blue Fire in a bottle (in the Ice Cavern) and pour it on King Zora to thaw him. "
        "Then talk to him." } },
    { RC_ZD_GS_FROZEN_WATERFALL, {
        "Adult, at night, on the frozen waterfall.",
        "Look at the frozen waterfall in Zora's Domain after dark.",
        "As an adult at night, the Gold Skulltula is on the frozen waterfall. Use the Hookshot or Boomerang "
        "(or a magic spin attack) to get it." } },
    { RC_ZD_TRADE_PRESCRIPTION, {
        "The king can help a sick friend.",
        "Give King Zora the Prescription, after he is thawed.",
        "As an adult, with King Zora thawed, show him the Prescription and talk to him." } },
    { RC_ZF_ICEBERG_FREESTANDING_POH, {
        "On the floating ice. Adult.",
        "Jump across the ice floes in Zora's Fountain.",
        "As an adult, jump across the ice in Zora's Fountain to the largest iceberg. The item is on it." } },
    { RC_ZF_BOTTOM_FREESTANDING_POH, {
        "At the bottom of the lake.",
        "Sink to the bottom of Zora's Fountain. Iron Boots.",
        "As an adult, put on the Iron Boots in Zora's Fountain and sink to the floor. The item is on the "
        "bottom; watch your air." } },
    { RC_ZF_GS_TREE, {
        "Shake a tree. Child only.",
        "Roll into the tree in Zora's Fountain.",
        "As a child, roll into the tree in Zora's Fountain. Kill the Gold Skulltula that falls and take the "
        "token." } },
    { RC_ZF_GS_ABOVE_THE_LOG, {
        "Child, at night, up on a wall.",
        "Look above the log in Zora's Fountain after dark. Boomerang.",
        "As a child at night, the Gold Skulltula is on the wall above the log. Use the Boomerang to kill it "
        "and bring the token back." } },
    { RC_ZF_GS_HIDDEN_CAVE, {
        "Adult, at night, in a hidden cave.",
        "A silver rock in Zora's Fountain hides a cave. Silver Gauntlets and explosives.",
        "As an adult at night, lift the silver rock in Zora's Fountain with the Silver Gauntlets and blow up "
        "(or smash) the wall behind it. Climb up inside the cave and kill the Gold Skulltula; a thrown bomb "
        "or the Hookshot works." } },

    // ---------------------------------------------------------------------------------------------------------
    // Lake Hylia
    { RC_LH_UNDERWATER_ITEM, {
        "Something lies at the bottom of the water. Child.",
        "Dive in the water near the lake's entrance as a child. Silver Scale.",
        "As a child, dive into the water in Lake Hylia (the Silver Scale lets you go deep) and grab the item "
        "on the bottom." } },
    { RC_LH_SUN, {
        "Shoot the sun.",
        "As an adult, stand on the island and shoot at the sun at dawn with the Bow.",
        "As an adult with the Bow, get to the island in Lake Hylia (after the water is back, or via the "
        "scarecrow). At sunrise, aim at the sun and shoot. A fire item falls onto the island." } },
    { RC_LH_FREESTANDING_POH, {
        "On top of the lab.",
        "Get onto the roof of the Lakeside Laboratory. A bean or the scarecrow can help.",
        "As an adult, ride the magic bean platform (plant it near the lab as a child) or Hookshot the "
        "scarecrow (Scarecrow's Song) to reach the top of the lab and take the item." } },
    { RC_LH_LAB_DIVE, {
        "A scientist wants you to dive deep.",
        "Dive to the bottom of the lab's pool. Golden Scale.",
        "With the Golden Scale, dive to the bottom of the pool inside the Lakeside Laboratory, then talk to "
        "the scientist." } },
    { RC_LH_CHILD_LOACH_1, {
        "A big fish.",
        "Catch the Hylian Loach in the fishing pond.",
        "Rent a rod at the fishing pond. The Loach is a large spotted fish that hides near the bottom; a "
        "sinking lure and patience help." } },
    { RC_LH_GS_BEAN_PATCH, {
        "Something lives under the soft soil.",
        "Lake Hylia has a soil patch near the lab. Bring bugs.",
        "Release bugs from a bottle on the soft soil near the Lakeside Laboratory. Kill the Gold Skulltula "
        "and take the token." } },
    { RC_LH_GS_LAB_WALL, {
        "Child, at night, on the lab.",
        "Look at the walls of the Lakeside Laboratory after dark. Boomerang.",
        "As a child at night, the Gold Skulltula is on the lab's wall. Use the Boomerang to kill it and bring "
        "back the token." } },
    { RC_LH_GS_SMALL_ISLAND, {
        "Child, at night, on an island.",
        "Swim to the small island in Lake Hylia after dark.",
        "As a child at night, swim out to the small island in the lake. The Gold Skulltula is there; kill it "
        "and take the token." } },
    { RC_LH_GS_TREE, {
        "Adult, at night, high in a tree.",
        "Look at the tall tree on the island after dark. Longshot.",
        "As an adult at night, the Gold Skulltula is high in the tree on the lake island. Only the Longshot "
        "reaches it." } },
    { RC_LH_GS_LAB_CRATE, {
        "Underwater, in a crate.",
        "Sink to the bottom of the lab's pool with the Iron Boots.",
        "As an adult, wear the Iron Boots in the lab's pool and break the crate at the bottom (Hookshot it). "
        "A Gold Skulltula is inside." } },

    // ---------------------------------------------------------------------------------------------------------
    // Gerudo Valley, Fortress, Wasteland, Colossus
    { RC_GV_WATERFALL_FREESTANDING_POH, {
        "Behind falling water. A bird can help you get there.",
        "As a child, carry the cucco from the valley entrance and glide down. Or swim up from the river.",
        "As a child, pick up the cucco near the start of Gerudo Valley, jump off toward the waterfall and glide "
        "down to the ledge behind it. Without a cucco, drop into the river and swim up to the alcove (you need "
        "a scale) and climb in." } },
    { RC_GV_CRATE_FREESTANDING_POH, {
        "Inside a crate on a ledge. A bird can help you get there.",
        "As a child, glide down with the cucco from the valley entrance. As an adult, the Longshot reaches it.",
        "As a child, carry the cucco from the start of Gerudo Valley and glide down to the ledge with the "
        "crate, then roll into the crate. As an adult, Longshot over to the ledge." } },
    { RC_GV_CHEST, {
        "Behind rocks that need a heavy hit.",
        "Smash the rocks in front of the tent area with the Megaton Hammer as an adult.",
        "As an adult, cross the bridge in Gerudo Valley. Smash the boulders on the ledge with the Megaton "
        "Hammer to reach the chest." } },
    { RC_GV_COW, {
        "A cow by the river.",
        "As a child, glide down with a cucco to the stream below the valley entrance. Epona's Song.",
        "As a child, pick up the cucco near the start of Gerudo Valley and glide down to the stream area "
        "where the cow is. Play Epona's Song next to it." } },
    { RC_GV_GS_SMALL_BRIDGE, {
        "Child, at night, under a small bridge.",
        "Look under the small bridge near the valley's entrance after dark. Boomerang.",
        "As a child at night, look under the small wooden bridge near the start of Gerudo Valley. Use the "
        "Boomerang to kill the Gold Skulltula and bring back the token." } },
    { RC_GV_GS_BEAN_PATCH, {
        "Something lives under the soft soil.",
        "There's a soil patch by the river in Gerudo Valley.",
        "Get down to the river in Gerudo Valley, release bugs on the soft soil there, and kill the Gold "
        "Skulltula." } },
    { RC_GV_GS_BEHIND_TENT, {
        "Adult, at night, behind the tent.",
        "Look behind the carpenters' tent after dark. Hookshot.",
        "As an adult at night, walk behind the carpenters' tent across the bridge. Hookshot the Gold "
        "Skulltula on the wall and pull in the token." } },
    { RC_GV_GS_PILLAR, {
        "Adult, at night, on a rock pillar.",
        "Look at the stone pillar near the tent after dark. Hookshot.",
        "As an adult at night, find the Gold Skulltula on the rock pillar on the far side of the bridge. "
        "Hookshot it." } },
    { RC_GV_TRADE_SAW, {
        "Return a borrowed tool.",
        "Give the Poacher's Saw to the head carpenter in Gerudo Valley.",
        "As an adult, take the Poacher's Saw to the carpenter boss by the tent across the bridge in Gerudo "
        "Valley." } },
    { RC_GF_CHEST, {
        "On top of the fortress.",
        "Climb onto the fortress roof as an adult. Hookshot or Longshot help.",
        "As an adult, get to the top of the Gerudo Fortress (Hookshot onto the roof edges, or Longshot "
        "across). The chest is on the very top." } },
    { RC_GF_HBA_1000_POINTS, {
        "An archery contest on horseback.",
        "Play horseback archery at the fortress as an adult with Epona and the Bow. Daytime.",
        "As an adult with the Gerudo membership card, Epona and the Bow, pay to play horseback archery. Score "
        "1000 points." } },
    { RC_GF_HBA_1500_POINTS, {
        "An archery contest on horseback, a high score.",
        "Play horseback archery and do really well.",
        "As an adult, play horseback archery and score 1500 points. Shoot the pots and aim for the inner rings "
        "of the targets." } },
    { RC_GF_GS_TOP_FLOOR, {
        "Adult, at night, on the fortress.",
        "Climb high on the Gerudo Fortress after dark.",
        "As an adult at night, the Gold Skulltula is on the top part of the fortress. Climb up there and kill "
        "it." } },
    { RC_GF_HBA_RANGE_GS, {
        "Adult, at night, at the archery range.",
        "Look at the target posts at the horseback archery range after dark.",
        "As an adult at night, the Gold Skulltula is on a post at the archery range. Use the Hookshot or "
        "Boomerang to kill it." } },
    { RC_WASTELAND_CHEST, {
        "Light a fire in the desert.",
        "Find the building in the middle of the Haunted Wasteland and light its torches.",
        "In the Haunted Wasteland, follow the flags to the stone building. Go down into it and light the "
        "torches (Din's Fire) to make the chest appear." } },
    { RC_WASTELAND_BOMBCHU_SALESMAN, {
        "A carpet merchant in the desert.",
        "Reach the man on the flying carpet in the Haunted Wasteland.",
        "In the Haunted Wasteland, cross the sand river (Hover Boots or a long jump) and find the man on the "
        "carpet. Pay him." } },
    { RC_COLOSSUS_FREESTANDING_POH, {
        "On a high ledge in the desert.",
        "Grow a magic bean at the colossus and ride the platform as an adult.",
        "Plant a magic bean in the soil at Desert Colossus as a child. As an adult, ride the platform to the "
        "ledge with the item." } },
    { RC_COLOSSUS_GS_TREE, {
        "Adult, at night, in a tree.",
        "Look up into the trees at Desert Colossus after dark. Hookshot.",
        "As an adult at night, the Gold Skulltula is in a tree at the colossus. Hookshot it." } },
    { RC_COLOSSUS_GS_HILL, {
        "Adult, at night, on a hill.",
        "Look at the sandy hill at the colossus after dark. Longshot or the bean platform.",
        "As an adult at night, the Gold Skulltula is on a hill at the colossus. Reach it with the Longshot or "
        "from the magic bean platform." } },
    { RC_COLOSSUS_GS_BEAN_PATCH, {
        "Something lives under the soft soil.",
        "The colossus has a soil patch. Bring bugs.",
        "Release bugs from a bottle on the soft soil at Desert Colossus and kill the Gold Skulltula." } },
    { RC_COLOSSUS_DEKU_SCRUB_GROTTO_FRONT, {
        "Under a big silver rock.",
        "Lift the silver rock at the colossus with the Silver Gauntlets.",
        "As an adult with the Silver Gauntlets, lift the large silver rock at Desert Colossus. Drop into the "
        "grotto, stun the scrubs and talk to them to buy." } },
    { RC_COLOSSUS_DEKU_SCRUB_GROTTO_REAR, {
        "Under a big silver rock.",
        "Lift the silver rock at the colossus with the Silver Gauntlets.",
        "As an adult with the Silver Gauntlets, lift the large silver rock at Desert Colossus. Drop into the "
        "grotto, stun the scrubs and talk to them to buy." } },

    // ---------------------------------------------------------------------------------------------------------
    // Songs and special rewards
    { RC_SONG_FROM_IMPA, {
        "Meet the princess's guardian.",
        "Talk to Impa in the castle courtyard after meeting Zelda.",
        "As a child, after meeting Zelda with her letter in hand, Impa teaches you this as you leave." } },
    { RC_SONG_FROM_MALON, {
        "A girl sings at the ranch.",
        "Talk to Malon at Lon Lon Ranch as a child while holding your ocarina.",
        "As a child in the daytime, talk to Malon in the ranch corral with the ocarina." } },
    { RC_SONG_FROM_SARIA, {
        "A friend waits in the meadow.",
        "Go through the maze in the Sacred Forest Meadow as a child.",
        "As a child, go through the Lost Woods to the Sacred Forest Meadow, get through the maze and talk to "
        "Saria at the top." } },
    { RC_SONG_FROM_WINDMILL, {
        "A grumpy man in a windmill.",
        "Play a song for the man in the Kakariko windmill as an adult.",
        "As an adult, go into the windmill in Kakariko and play the Song of Time to the man there." } },
    { RC_SONG_FROM_ROYAL_FAMILYS_TOMB, {
        "Read the royal tomb's stone.",
        "Go deep into the royal tomb in the graveyard.",
        "Open the royal tomb with Zelda's Lullaby, go through it (light torches, defeat enemies) and read the "
        "stone at the end." } },
    { RC_SHEIK_IN_FOREST, {
        "A mysterious figure in the meadow.",
        "Visit the Sacred Forest Meadow as an adult.",
        "As an adult, go through the Sacred Forest Meadow maze to the top. Sheik is waiting." } },
    { RC_SHEIK_IN_CRATER, {
        "A mysterious figure by the lava.",
        "Enter Death Mountain Crater as an adult.",
        "As an adult, go into Death Mountain Crater and walk toward the Fire Temple. Sheik appears." } },
    { RC_SHEIK_IN_ICE_CAVERN, {
        "A mysterious figure in the cold.",
        "Go through the Ice Cavern as an adult.",
        "As an adult, clear the Ice Cavern to its last room. Sheik appears there." } },
    { RC_SHEIK_AT_COLOSSUS, {
        "A mysterious figure in the desert.",
        "Reach Desert Colossus as an adult.",
        "As an adult, cross the Haunted Wasteland and walk into Desert Colossus. Sheik appears." } },
    { RC_SHEIK_IN_KAKARIKO, {
        "A mysterious figure in a burning village.",
        "Visit Kakariko as an adult after getting the first three medallions.",
        "As an adult with the Forest, Fire and Water Medallions, walk into Kakariko Village." } },
    { RC_SHEIK_AT_TEMPLE, {
        "A mysterious figure in a holy place.",
        "Visit the Temple of Time as an adult with the Forest Medallion.",
        "As an adult with the Forest Medallion, walk into the Temple of Time." } },

    // ---------------------------------------------------------------------------------------------------------
    // Deku Tree
    { RC_DEKU_TREE_MAP_CHEST, {
        "Right in front of you.",
        "Look in the big main room.",
        "The chest is in the lobby of the Deku Tree, on the ground floor." } },
    { RC_DEKU_TREE_SLINGSHOT_CHEST, {
        "Behind a scrub, upstairs.",
        "Climb to the first upper floor and go through the door. Defeat the scrub inside.",
        "Climb the vines to the second floor and go through the door. Hit the Deku Scrub by reflecting its "
        "nut with your shield, then open the chest." } },
    { RC_DEKU_TREE_SLINGSHOT_ROOM_SIDE_CHEST, {
        "Up a vine in the scrub room.",
        "In the room where you fought the scrub, climb up.",
        "In the Slingshot room, climb the vines on the wall to a ledge; the chest is there." } },
    { RC_DEKU_TREE_COMPASS_CHEST, {
        "Light the way.",
        "Near the top of the tree, burn the webs or light the torches.",
        "Go to the top floor of the Deku Tree. In the room off the walkway, the chest is in the open." } },
    { RC_DEKU_TREE_COMPASS_ROOM_SIDE_CHEST, {
        "Behind a web you have to burn.",
        "In the compass room, burn the web on the wall.",
        "In the compass room, light a Deku Stick on the torch and burn the web on the wall. The chest is "
        "behind it." } },
    { RC_DEKU_TREE_BASEMENT_CHEST, {
        "Down in the basement, behind a gate.",
        "Drop through the web in the lobby to reach the basement. Light the torches to open the way.",
        "Burn or break the web on the lobby floor and fall into the basement. Light the torches with a Deku "
        "Stick to open the gate and reach the chest." } },
    { RC_DEKU_TREE_GS_COMPASS_ROOM, {
        "In the compass room.",
        "Look at the vines in the compass room.",
        "In the compass room, the Gold Skulltula is on the vine wall. Kill it and take the token." } },
    { RC_DEKU_TREE_GS_BASEMENT_VINES, {
        "In the basement, on the vines.",
        "Look up at the vines in the basement.",
        "In the Deku Tree basement, kill the Gold Skulltula on the vines (Slingshot, Boomerang or sword from "
        "a jump) and take the token." } },
    { RC_DEKU_TREE_GS_BASEMENT_GATE, {
        "In the basement, behind the gate.",
        "Open the basement gate.",
        "In the basement, the Gold Skulltula is near the gate; kill it and grab the token." } },
    { RC_DEKU_TREE_GS_BASEMENT_BACK_ROOM, {
        "In a back room of the basement, high up.",
        "Go deeper in the basement; burn a web and bomb a wall. Boomerang.",
        "In the lower basement, burn the web, bomb the cracked wall and enter the back room. Use the Boomerang "
        "to get the Gold Skulltula high on the wall." } },

    // ---------------------------------------------------------------------------------------------------------
    // Dodongo's Cavern
    { RC_DODONGOS_CAVERN_MAP_CHEST, {
        "Behind a wall in the main room.",
        "Blow up a wall in the big main room.",
        "In the big main room of Dodongo's Cavern, bomb the cracked wall near the entrance. The chest is "
        "behind it." } },
    { RC_DODONGOS_CAVERN_COMPASS_CHEST, {
        "Past the statues.",
        "Go through the room with the Armos statues near the start.",
        "From the main room, go through the door to the statue room. Defeat or avoid the Armos and open the "
        "chest." } },
    { RC_DODONGOS_CAVERN_BOMB_BAG_CHEST, {
        "At the top of the cavern.",
        "Climb the stairs and cross the bridges on the upper floor.",
        "On the upper floor of Dodongo's Cavern, cross the walkways to the end. The chest is past the "
        "Lizalfos room." } },
    { RC_DODONGOS_CAVERN_END_OF_BRIDGE_CHEST, {
        "At the end of a broken bridge.",
        "On the upper floor, look at the end of the bridge over the main room. Explosives.",
        "On the upper floor, walk to the end of the bridge over the main room. Blow up the rock wall there to "
        "reach the chest." } },
    { RC_DODONGOS_CAVERN_BOSS_ROOM_CHEST, {
        "Near the boss.",
        "After the boss room, look for a chest.",
        "In the room above King Dodongo's lair, the chest sits in the room before you drop down to the boss." } },

    // ---------------------------------------------------------------------------------------------------------
    // Bottom of the Well (child only)
    { RC_BOTTOM_OF_THE_WELL_LENS_OF_TRUTH_CHEST, {
        "Defeat what lurks below. Child only.",
        "Drop into the hole in the well's basement and defeat the boss there.",
        "As a child, find the hole into the well's lowest level. Defeat the Dead Hand there; the chest appears "
        "afterwards." } },
    { RC_BOTTOM_OF_THE_WELL_INVISIBLE_CHEST, {
        "You need to see what is invisible.",
        "Use the Lens of Truth in the Dead Hand's room.",
        "In the Dead Hand's room, use the Lens of Truth to find the invisible chest." } },
    { RC_BOTTOM_OF_THE_WELL_COMPASS_CHEST, {
        "Hidden in plain sight.",
        "The Lens of Truth shows the way through the walls.",
        "Use the Lens of Truth near the centre room of the well to find the hidden passages, then reach the "
        "chest." } },

    // ---------------------------------------------------------------------------------------------------------
    // Forest Temple
    { RC_FOREST_TEMPLE_FIRST_ROOM_CHEST, {
        "Before you even go in.",
        "Look up in the first room. Hookshot.",
        "In the first room of the Forest Temple, Hookshot up to the tree branch and drop onto the ledge with "
        "the chest." } },
    { RC_FOREST_TEMPLE_FIRST_STALFOS_CHEST, {
        "A fight first.",
        "Defeat the Stalfos in the room off the lobby.",
        "Go through the door on the left side of the lobby and defeat the Stalfos. The chest appears." } },
    { RC_FOREST_TEMPLE_WELL_CHEST, {
        "At the bottom of a dried well.",
        "Drain the water in the courtyard, then go down the well.",
        "Hit the switch that drains the well in the east courtyard (it's in a room above). Then go down into "
        "the well; the chest is at the bottom." } },
    { RC_FOREST_TEMPLE_BOW_CHEST, {
        "Defeat skeletons in the upper rooms.",
        "In the upper west side, defeat the Stalfos.",
        "Go up into the west area of the temple, through the twisted hallway. Defeat the Stalfos in the room "
        "to make the chest appear." } },
    { RC_FOREST_TEMPLE_BOSS_KEY_CHEST, {
        "After the twisted hallway.",
        "Shoot the eye switch to fix the hallway, then follow it.",
        "Use the Bow to shoot the eye above the door to straighten the twisted hallway, then cross it to the "
        "chest." } },

    // ---------------------------------------------------------------------------------------------------------
    // Ice Cavern
    { RC_ICE_CAVERN_IRON_BOOTS_CHEST, {
        "At the end of the cavern. Defeat a wolf.",
        "Go to the last room of the Ice Cavern and defeat the White Wolfos.",
        "Get through the Ice Cavern to the last room, defeat the White Wolfos and open the chest." } },
    { RC_ICE_CAVERN_MAP_CHEST, {
        "Frozen in red ice.",
        "Melt the red ice in the map room with Blue Fire.",
        "Catch Blue Fire in a bottle from the cavern and pour it on the red ice around the chest." } },
    { RC_ICE_CAVERN_COMPASS_CHEST, {
        "Frozen in red ice.",
        "Melt the red ice with Blue Fire.",
        "Catch Blue Fire in a bottle and pour it on the red ice in the compass room." } },
    { RC_ICE_CAVERN_FREESTANDING_POH, {
        "Frozen in red ice.",
        "In the compass room, melt the red ice.",
        "Pour Blue Fire on the red ice in the compass room to free the item." } },

    // ---------------------------------------------------------------------------------------------------------
    // Later dungeons (first batch)
    { RC_FIRE_TEMPLE_SCARECROW_CHEST, {
        "A friend who remembers your tune.",
        "High in the Fire Temple, a scarecrow can appear if you play its song. Hookshot to it.",
        "Teach the Scarecrow's Song at Lake Hylia first. Near the top of the Fire Temple, play it where the "
        "path seems to end; a scarecrow appears. Hookshot to it to reach the chest." } },
    { RC_FIRE_TEMPLE_MEGATON_HAMMER_CHEST, {
        "At the very top, after a fiery dancer.",
        "Climb to the top floors of the Fire Temple and defeat the Flare Dancer there.",
        "Work your way to the top of the Fire Temple. Defeat the Flare Dancer (hit it once its flames go "
        "out; the Hookshot knocks it out of its fire). The way on to the chest opens." } },
    { RC_WATER_TEMPLE_LONGSHOT_CHEST, {
        "Face yourself.",
        "Find the misty room with the lone tree and defeat your shadow.",
        "Reach the room with the tree on a small island in shallow water. Defeat Dark Link (Din's Fire or "
        "the Megaton Hammer make it much easier). The door behind leads to the chest." } },
    { RC_WATER_TEMPLE_RIVER_CHEST, {
        "Downstream, past a switch you have to shoot.",
        "Follow the river room with whirlpools. Shoot the eye switch with the Bow.",
        "Ride the current in the river room (Iron Boots on to walk the bottom, off to swim), avoiding the "
        "whirlpools. At the end, shoot the eye switch with an arrow to open the gate to the chest." } },
    { RC_SHADOW_TEMPLE_HOVER_BOOTS_CHEST, {
        "Defeat what waits in the dark room.",
        "Use the Lens of Truth to find the way in the first area, then defeat the Dead Hand.",
        "In the first part of the Shadow Temple, use the Lens of Truth to find the fake walls. Reach the room "
        "with the Dead Hand and defeat it; the chest appears." } },
    { RC_SPIRIT_TEMPLE_SILVER_GAUNTLETS_CHEST, {
        "Out on a giant hand. Child side.",
        "Go up the child side of the Spirit Temple and defeat the Iron Knuckle at the end.",
        "As a child, go through the crawl space side of the Spirit Temple to the top. Defeat the Iron "
        "Knuckle, then walk out onto the statue's hand outside to the chest." } },
    { RC_SPIRIT_TEMPLE_MIRROR_SHIELD_CHEST, {
        "Out on a giant hand. Adult side.",
        "Go up the adult side of the Spirit Temple and defeat the Iron Knuckle near the top.",
        "As an adult (Silver Gauntlets move the block at the start), climb the adult side of the Spirit "
        "Temple. Defeat the Iron Knuckle, then go out onto the statue's other hand to the chest." } },
    { RC_GERUDO_TRAINING_GROUND_HIDDEN_CEILING_CHEST, {
        "You can't see this one. Look up.",
        "Use the Lens of Truth in the room with the high ledge.",
        "In the Gerudo Training Ground, use the Lens of Truth in each room and look up at the ledges. One "
        "hides a chest. Reach it with the Hookshot or a jump." } },
    { RC_GERUDO_TRAINING_GROUND_EYE_STATUE_CHEST, {
        "Eyes that must be shot.",
        "Shoot the eye statues with the Bow.",
        "In the room with the eye statues, shoot each eye with an arrow. When all are hit, the chest "
        "appears." } },
    { RC_GANONS_CASTLE_LIGHT_TRIAL_LULLABY_CHEST, {
        "A royal tune.",
        "Play a song in the Light Trial.",
        "In the Light Trial, play Zelda's Lullaby in the room with the Triforce mark to make the chest "
        "appear." } },
    { RC_GANONS_CASTLE_SPIRIT_TRIAL_INVISIBLE_CHEST, {
        "You can't see it.",
        "Use the Lens of Truth in the Spirit Trial.",
        "In the Spirit Trial, use the Lens of Truth to find the invisible chest." } },
    { RC_TOT_MASTER_SWORD, {
        "A sword waits behind the Door of Time.",
        "Open the Door of Time in the Temple of Time.",
        "With the Ocarina of Time and the three spiritual stones, play the Song of Time at the altar in the "
        "Temple of Time. Go through the open door and approach the pedestal." } },
    { RC_TOT_LIGHT_ARROWS_CUTSCENE, {
        "A princess reveals herself.",
        "Visit the Temple of Time as an adult with the Shadow and Spirit Medallions.",
        "As an adult with the Shadow and Spirit Medallions, walk into the Temple of Time. After the "
        "cutscene, the reward is yours." } },
};
// clang-format on

const std::unordered_map<RandomizerCheck, const DuoHint*>& HintMap() {
    static const std::unordered_map<RandomizerCheck, const DuoHint*> map = [] {
        std::unordered_map<RandomizerCheck, const DuoHint*> m;
        for (const Entry& entry : kHints) {
            m[entry.rc] = &entry.hint;
        }
        return m;
    }();
    return map;
}

} // namespace

const DuoHint* DuoHints_Find(RandomizerCheck rc) {
    const auto& map = HintMap();
    auto it = map.find(rc);
    return it == map.end() ? nullptr : it->second;
}

int DuoHints_Count() {
    return (int)HintMap().size();
}

const char* DuoHints_GeneralTip(RandomizerCheckType type) {
    switch (type) {
        case RCTYPE_SKULL_TOKEN:
            return "Gold Skulltulas rattle when you're near. Many outdoor ones only come out at night. Some are "
                   "on high walls (Boomerang or Hookshot), some fall out of trees you roll into, some hide in "
                   "crates, and some live under soft soil (release bugs on it).";
        case RCTYPE_COW:
            return "Stand next to the cow and play Epona's Song.";
        case RCTYPE_SCRUB:
            return "Business Scrubs hide in the ground and pop up when you get close. Stun one (reflect its nut "
                   "with your shield, or throw a Deku Nut) and talk to it to buy what it sells.";
        case RCTYPE_SHOP:
            return "Buy it from the shop. Check the price: you may need a bigger wallet.";
        case RCTYPE_MERCHANT:
            return "Talk to the merchant and pay the price.";
        case RCTYPE_FROG_SONG:
            return "As a child, stand on the log in Zora's River and play this song to the frogs.";
        case RCTYPE_ADULT_TRADE:
            return "Part of the adult trading chain: bring the item you are holding to the person who wants it.";
        case RCTYPE_POT:
            return "Break the pot: lift and throw it, or hit it with a sword or other weapon.";
        case RCTYPE_CRATE:
        case RCTYPE_NLCRATE:
            return "Break the crate: roll into it, or use explosives or the Hammer.";
        case RCTYPE_SMALL_CRATE:
            return "Pick up the small crate and throw it, or hit it.";
        case RCTYPE_BEEHIVE:
            return "Knock the beehive down with something thrown or shot: Slingshot, Boomerang, Bow, bombs.";
        case RCTYPE_TREE:
        case RCTYPE_NLTREE:
            return "Roll into the tree to shake something loose.";
        case RCTYPE_BUSH:
            return "Cut or lift the bush.";
        case RCTYPE_ROCK:
            return "Lift the rock (you may need a bracelet or gauntlets), or blow it up.";
        case RCTYPE_BOULDER:
            return "Blow up or smash the boulder.";
        case RCTYPE_FREESTANDING:
            return "The item is lying out in the open somewhere in this area; the trick is reaching it.";
        case RCTYPE_SILVER:
            return "Collect this silver rupee; picking up all of a room's silver rupees opens something.";
        case RCTYPE_GOSSIP_STONE:
            return "Gossip Stones tell you more if you wear the Mask of Truth.";
        case RCTYPE_DUNGEON_REWARD:
            return "Defeat the dungeon's boss and step into the blue light.";
        case RCTYPE_BOSS_HEART_OR_OTHER_REWARD:
            return "Defeat the boss (or reach the end of the area) and pick it up.";
        default:
            return nullptr;
    }
}
