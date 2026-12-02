// Duo build: hint text for the hint system. See DuoHints.h.
//
// Written from general knowledge of Ocarina of Time and checked against SoH's own randomizer logic files
// (location_access/*.cpp) for age, time of day and item requirements. duo-0.7.1 dropped the first ("nudge") tier
// and rewrote the rest as full sentences, each approach stating the age and time of day where they matter. Hints
// describe the vanilla (non-Master-Quest) layouts. Directions such as "left" or "right" are given as you first
// walk into the area.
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
        "As a child, look along the edges of the village for a low hole in a wall that you can crawl "
        "through.",
        "As a child, crawl through the small hole at the edge of the village. It leads to a short maze "
        "with a boulder that rolls around it. Wait for the boulder to pass, follow the path to the end "
        "and open the chest." } },
    { RC_KF_STORMS_GROTTO_CHEST, {
        "Look near the entrance to the Lost Woods. You will need the Song of Storms to open the way.",
        "Climb up to the ledge in front of the Lost Woods entrance and play the Song of Storms there. A "
        "hole opens in the ground. Drop in and open the chest." } },
    { RC_KF_GS_KNOW_IT_ALL_HOUSE, {
        "As a child at night, check the outside walls of the Know-It-All Brothers' house.",
        "As a child at night, walk around the Know-It-All Brothers' house. The Gold Skulltula is on the "
        "back wall. Hit it with your sword or Slingshot, then pick up the token." } },
    { RC_KF_GS_HOUSE_OF_TWINS, {
        "Look up at the walls of the House of Twins after dark as an adult.",
        "As an adult at night, the Gold Skulltula is high on the wall of the House of Twins. Use the "
        "Hookshot to kill it and pull the token to you." } },
    { RC_KF_GS_BEAN_PATCH, {
        "Find the patch of soft soil in the village. Bugs scare Gold Skulltulas out of soil.",
        "Catch some bugs in a bottle (lift rocks or cut grass to find them). Stand on the soft soil patch"
        " in Kokiri Forest and release them. A Gold Skulltula crawls out; kill it and take the token." } },
    { RC_KF_LINKS_HOUSE_COW, {
        "As an adult who already owns Epona, win the obstacle course race at Lon Lon Ranch, then go back "
        "to your house in Kokiri Forest.",
        "As an adult with Epona, beat Malon's obstacle course record at Lon Lon Ranch. A cow is delivered"
        " to your house in Kokiri Forest. Go inside and play Epona's Song next to it." } },
    { RC_KF_MIDOS_TOP_LEFT_CHEST, {
        "This chest is inside Mido's house in Kokiri Forest.",
        "Mido's house has four chests, one in each corner of the room, and you can open all of them." } },
    { RC_KF_MIDOS_TOP_RIGHT_CHEST, {
        "This chest is inside Mido's house in Kokiri Forest.",
        "Mido's house has four chests, one in each corner of the room, and you can open all of them." } },
    { RC_KF_MIDOS_BOTTOM_LEFT_CHEST, {
        "This chest is inside Mido's house in Kokiri Forest.",
        "Mido's house has four chests, one in each corner of the room, and you can open all of them." } },
    { RC_KF_MIDOS_BOTTOM_RIGHT_CHEST, {
        "This chest is inside Mido's house in Kokiri Forest.",
        "Mido's house has four chests, one in each corner of the room, and you can open all of them." } },

    // ---------------------------------------------------------------------------------------------------------
    // Lost Woods
    { RC_LW_GIFT_FROM_SARIA, {
        "Leave Kokiri Forest the usual way, across the long wooden bridge.",
        "Walk out of Kokiri Forest over the bridge toward Hyrule Field. Saria is waiting on the bridge "
        "and gives you this as you pass." } },
    { RC_LW_SKULL_KID, {
        "As a child, find the Skull Kid sitting on a tree stump in the Lost Woods, close to the entrance."
        " You will need to know Saria's Song.",
        "As a child, find the Skull Kid sitting on a stump in the clearings near the Lost Woods entrance."
        " Stand in front of him and play Saria's Song." } },
    { RC_LW_OCARINA_MEMORY_GAME, {
        "As a child, find the two Skull Kids playing flutes on stumps in a clearing near the Lost Woods "
        "entrance, and bring your ocarina.",
        "As a child, find the clearing with two flute-playing Skull Kids on stumps. Talk to them and play"
        " back each tune they play. The tunes get longer; get through all the rounds to win." } },
    { RC_LW_TARGET_IN_WOODS, {
        "As a child, look for the clearing near the Lost Woods entrance that has a target in it. You will"
        " need the Slingshot.",
        "As a child with the Slingshot, find the round target in the Lost Woods clearings. Aim with first"
        " person view and hit the very centre. Keep trying until the prize appears." } },
    { RC_LW_NEAR_SHORTCUTS_GROTTO_CHEST, {
        "Look in the clearing that has the shortcuts to Goron City and Zora's River. You need explosives "
        "or the Megaton Hammer.",
        "In the Lost Woods clearing with the tunnel to Goron City and the pool that leads to Zora's "
        "River, find the rock that can be broken. Blow it up (or smash it) and drop into the hole "
        "underneath." } },
    { RC_LW_DEKU_SCRUB_GROTTO_FRONT, {
        "Follow the path past Mido toward the Sacred Forest Meadow. You need explosives or the Hammer.",
        "Go past Mido's spot on the way to the Sacred Forest Meadow. Look for a rock you can blow up; a "
        "grotto is underneath. Inside, walk up to the scrubs, stun them, and talk to them to buy." } },
    { RC_LW_DEKU_SCRUB_GROTTO_REAR, {
        "Follow the path past Mido toward the Sacred Forest Meadow. You need explosives or the Hammer.",
        "Go past Mido's spot on the way to the Sacred Forest Meadow. Look for a rock you can blow up; a "
        "grotto is underneath. Inside, walk up to the scrubs, stun them, and talk to them to buy." } },
    { RC_LW_DEKU_SCRUB_NEAR_BRIDGE, {
        "As a child, look in the low area under the bridge in the first clearing of the woods, where a "
        "scrub hides.",
        "As a child, drop down into the area beneath the bridge in the Lost Woods. Approach the scrub, "
        "stun it (a reflected nut or a Deku Nut works) and talk to it to buy." } },
    { RC_LW_DEKU_SCRUB_NEAR_DEKU_THEATER_LEFT, {
        "As a child, look near the Deku Theater on the way to the Sacred Forest Meadow, where two scrubs "
        "guard the path.",
        "As a child, go past Mido toward the meadow. Two scrubs pop up near the theater. Stun one and "
        "talk to it to buy." } },
    { RC_LW_DEKU_SCRUB_NEAR_DEKU_THEATER_RIGHT, {
        "As a child, look near the Deku Theater on the way to the Sacred Forest Meadow, where two scrubs "
        "guard the path.",
        "As a child, go past Mido toward the meadow. Two scrubs pop up near the theater. Stun one and "
        "talk to it to buy." } },
    { RC_DEKU_THEATER_SKULL_MASK, {
        "Visit the Deku Theater in the Lost Woods while wearing a mask.",
        "Enter the Deku Theater (a hole near the path to the Sacred Forest Meadow) wearing the Skull "
        "Mask, and talk to the scrubs on stage." } },
    { RC_DEKU_THEATER_MASK_OF_TRUTH, {
        "Visit the Deku Theater in the Lost Woods while wearing a mask.",
        "Enter the Deku Theater (a hole near the path to the Sacred Forest Meadow) wearing the Mask of "
        "Truth, and talk to the scrubs on stage." } },
    { RC_LW_GS_BEAN_PATCH_NEAR_BRIDGE, {
        "There is a soil patch in the first clearing of the Lost Woods. Bring bugs in a bottle.",
        "Release bugs from a bottle on the soft soil in the first Lost Woods clearing. Kill the Gold "
        "Skulltula that crawls out and take the token." } },
    { RC_LW_GS_BEAN_PATCH_NEAR_THEATER, {
        "There is a soil patch near the Deku Theater. Bring bugs in a bottle.",
        "Release bugs from a bottle on the soft soil near the Deku Theater. Kill the Gold Skulltula that "
        "crawls out and take the token." } },
    { RC_LW_GS_ABOVE_THEATER, {
        "Plant a magic bean near the Deku Theater as a child. Come back as an adult at night.",
        "As a child, plant a magic bean in the soil near the Deku Theater. As an adult at night, ride the"
        " bean's flying platform up to the Gold Skulltula above the theater, kill it and take the token." } },
    { RC_LW_TRADE_COJIRO, {
        "Take Cojiro to a young man resting in the Lost Woods, as an adult.",
        "As an adult, carry Cojiro into the Lost Woods and find the man sitting in the clearings near the"
        " entrance. Show Cojiro to him." } },

    // ---------------------------------------------------------------------------------------------------------
    // Sacred Forest Meadow
    { RC_SFM_WOLFOS_GROTTO_CHEST, {
        "Bomb the ground near the start of the meadow, before the maze. Be ready for two Wolfos.",
        "In the first part of the Sacred Forest Meadow, the ground hides a grotto. Use a bomb (or the "
        "Hammer) on the hidden spot. Inside, defeat both Wolfos; the chest appears when they are gone." } },
    { RC_SFM_DEKU_SCRUB_GROTTO_FRONT, {
        "Look in the meadow's upper area, by the Gossip Stone. You need the Song of Storms.",
        "Play the Song of Storms near the Gossip Stone in the Sacred Forest Meadow. Drop into the hole "
        "that opens, stun the scrubs and talk to them to buy." } },
    { RC_SFM_DEKU_SCRUB_GROTTO_REAR, {
        "Look in the meadow's upper area, by the Gossip Stone. You need the Song of Storms.",
        "Play the Song of Storms near the Gossip Stone in the Sacred Forest Meadow. Drop into the hole "
        "that opens, stun the scrubs and talk to them to buy." } },
    { RC_SFM_GS, {
        "As an adult at night, look at the walls near the Forest Temple end of the meadow. The Skulltula "
        "is within Hookshot range.",
        "As an adult at night, the Gold Skulltula is on a wall near the far end of the meadow. Hookshot "
        "it to kill it and pull in the token." } },

    // ---------------------------------------------------------------------------------------------------------
    // Hyrule Field
    { RC_HF_OCARINA_OF_TIME_ITEM, {
        "Have all three spiritual stones, then head toward the Hyrule Castle Town drawbridge.",
        "With the Kokiri Emerald, Goron Ruby and Zora Sapphire, walk to the Castle Town drawbridge in "
        "Hyrule Field. After the cutscene, swim into the moat and pick up the item that fell in." } },
    { RC_HF_OPEN_GROTTO_CHEST, {
        "Look for a hole in the ground in Hyrule Field that is already open, so you won't need bombs.",
        "Search the field for a hole that is already open (it looks like a dark circle in the grass). "
        "Drop in and open the chest." } },
    { RC_HF_NEAR_MARKET_GROTTO_CHEST, {
        "Search near the Castle Town drawbridge. You need explosives or the Hammer.",
        "Close to the Castle Town drawbridge, find the rock that can be destroyed. Blow it up (or smash "
        "it) and drop into the grotto underneath to find the chest." } },
    { RC_HF_SOUTHEAST_GROTTO_CHEST, {
        "Search the southeast part of the field. You need explosives or the Hammer.",
        "In the southeast part of Hyrule Field, find the rock that can be destroyed. Blow it up (or smash"
        " it) and drop into the grotto underneath to find the chest." } },
    { RC_HF_TEKTITE_GROTTO_FREESTANDING_POH, {
        "The grotto is hidden; bomb the right spot. You need the Golden Scale or Iron Boots.",
        "Find the hidden grotto with the Stone of Agony (it buzzes) and open it with a bomb. Inside, past"
        " the Tektites, the item is at the bottom of a deep pool. Dive with the Golden Scale or sink with"
        " the Iron Boots." } },
    { RC_HF_GS_NEAR_KAK_GROTTO, {
        "Bomb a hidden spot near the stairs up to Kakariko. Bring the Boomerang or Hookshot.",
        "Near the stairs to Kakariko Village, bomb the hidden grotto open. Inside, defeat the big "
        "Skulltula; the Gold Skulltula is high up behind it. Use the Boomerang or Hookshot to kill it and"
        " get the token." } },
    { RC_HF_GS_COW_GROTTO, {
        "This Gold Skulltula is in the same hidden grotto as a cow. Bring something to burn the web "
        "inside, plus the Boomerang or Hookshot.",
        "Open the hidden grotto (a child can bomb it; an adult needs the Hammer to break the rock on "
        "top). Burn the web with a Deku Stick lit on a torch, Din's Fire or Fire Arrows. The Gold "
        "Skulltula is behind; grab its token with the Boomerang or Hookshot." } },
    { RC_HF_COW_GROTTO_COW, {
        "This cow is inside a hidden grotto in Hyrule Field. Burn the web inside to reach it, and bring "
        "Epona's Song.",
        "Open the hidden grotto (child: bombs; adult: Hammer). Burn the web with fire, walk up to the cow"
        " and play Epona's Song." } },
    { RC_HF_DEKU_SCRUB_GROTTO, {
        "Look inside the fenced-off area of Hyrule Field. Bombs open the hidden grotto.",
        "Inside the fenced area of the field, bomb the hidden grotto open. Talk to the scrub inside (stun"
        " it first) to buy. The Stone of Agony helps find the spot." } },

    // ---------------------------------------------------------------------------------------------------------
    // Market and Castle
    { RC_MARKET_SHOOTING_GALLERY_REWARD, {
        "As a child, play the Castle Town shooting gallery with the Slingshot.",
        "As a child with the Slingshot, pay to play the shooting gallery in Castle Town. Hit every target"
        " in one round to win." } },
    { RC_MARKET_LOST_DOG, {
        "As a child at night, find the dog that runs around in the back alley of Castle Town and bring it"
        " to its owner.",
        "As a child at night, search the Castle Town back alley for the white dog called Richard (it "
        "follows you when you get close). Lead it to the woman in the house in the alley." } },
    { RC_MARKET_BOMBCHU_BOWLING_FIRST_PRIZE, {
        "Play Bombchu Bowling in Castle Town. You need a Bomb Bag to be allowed in.",
        "Pay to play Bombchu Bowling and hit the targets in the alley with the Bombchus you are given. "
        "The prizes change as you win them." } },
    { RC_MARKET_BOMBCHU_BOWLING_SECOND_PRIZE, {
        "Play Bombchu Bowling in Castle Town. You need a Bomb Bag to be allowed in.",
        "Pay to play Bombchu Bowling and hit the targets in the alley with the Bombchus you are given. "
        "The prizes change as you win them." } },
    { RC_MARKET_TREASURE_CHEST_GAME_REWARD, {
        "Play the Treasure Chest Shop game at night. The Lens of Truth helps a lot.",
        "Pay to play at the Treasure Chest Shop. In each room, pick one of two chests; a key lets you go "
        "on. Use the Lens of Truth to see inside the chests and always pick the right one." } },
    { RC_MARKET_10_BIG_POES, {
        "Catch Big Poes in Hyrule Field on horseback as an adult, and sell them at the shop by the Castle"
        " Town gate.",
        "As an adult riding Epona, find Big Poes in Hyrule Field, shoot them with arrows and catch them "
        "in bottles. Sell them to the ghost shop man near the Castle Town entrance. Ten sold earns the "
        "reward." } },
    { RC_MARKET_GS_GUARD_HOUSE, {
        "As a child, look inside the crates in the guard's house by the Castle Town entrance.",
        "As a child, go into the guard house next to the Castle Town gate. Break the crates (roll into "
        "them); a Gold Skulltula is behind one." } },
    { RC_HC_MALON_EGG, {
        "Talk to Malon outside Hyrule Castle as a child.",
        "As a child, go to Hyrule Castle in the daytime and talk to Malon near the vines." } },
    { RC_HC_ZELDAS_LETTER, {
        "Get into the castle courtyard as a child without being spotted.",
        "As a child, wake Talon with the Chicken (Weird Egg), push the crates to the water, climb the "
        "vines, go through the drain pipe and sneak past the guards in the courtyard to Zelda." } },
    { RC_HC_GS_TREE, {
        "As a child, roll into the trees around the castle grounds.",
        "As a child, roll into the lone tree near the castle moat. A Gold Skulltula drops out; kill it "
        "and take the token." } },
    { RC_HC_GS_STORMS_GROTTO, {
        "Play the Song of Storms near the tree outside the castle. Inside, break a cracked wall.",
        "As a child, play the Song of Storms by the lone tree near the castle. In the grotto, blow up the"
        " cracked wall. The Gold Skulltula is behind; grab the token with the Boomerang or Hookshot." } },

    // ---------------------------------------------------------------------------------------------------------
    // Lon Lon Ranch
    { RC_LLR_TALONS_CHICKENS, {
        "As a child in the daytime, play Talon's cucco game in the ranch house after he has come home "
        "from the castle.",
        "As a child in the daytime, pay Talon in the ranch house to play. Pick up the three special "
        "cuccos among all the others and throw them to him before time runs out." } },
    { RC_LLR_FREESTANDING_POH, {
        "As a child, look in the shed behind the ranch house. You will need to move boxes and crawl "
        "through a gap.",
        "As a child, enter the shed at the ranch. Move the crates away and crawl through the small gap at"
        " the back to reach the item." } },
    { RC_LLR_GS_TREE, {
        "As a child, roll into the trees around the ranch.",
        "As a child, roll into the trees near the ranch's outer wall until a Gold Skulltula falls out. "
        "Kill it and take the token." } },
    { RC_LLR_GS_RAIN_SHED, {
        "As a child at night, look at the wall of the shed near the corral.",
        "As a child at night, the Gold Skulltula is on the wall of the small shed. Hit it and take the "
        "token." } },
    { RC_LLR_GS_HOUSE_WINDOW, {
        "As a child at night, look up at the ranch house. You will need the Boomerang or the Hookshot to "
        "reach it.",
        "As a child at night, the Gold Skulltula is high on the ranch house wall near a window. Use the "
        "Boomerang to kill it and bring back the token." } },
    { RC_LLR_GS_BACK_WALL, {
        "As a child at night, look along the ranch's outer wall. You will need the Boomerang or the "
        "Hookshot to reach it.",
        "As a child at night, follow the ranch's outer wall to the back. The Gold Skulltula is on it; use"
        " the Boomerang to kill it and fetch the token." } },
    { RC_LLR_DEKU_SCRUB_GROTTO_LEFT, {
        "Look inside the ranch near the trees. The grotto is open to a child.",
        "As a child, find the grotto near the trees inside the ranch. Inside, stun the scrubs and talk to"
        " them to buy." } },
    { RC_LLR_DEKU_SCRUB_GROTTO_CENTER, {
        "Look inside the ranch near the trees. The grotto is open to a child.",
        "As a child, find the grotto near the trees inside the ranch. Inside, stun the scrubs and talk to"
        " them to buy." } },
    { RC_LLR_DEKU_SCRUB_GROTTO_RIGHT, {
        "Look inside the ranch near the trees. The grotto is open to a child.",
        "As a child, find the grotto near the trees inside the ranch. Inside, stun the scrubs and talk to"
        " them to buy." } },

    // ---------------------------------------------------------------------------------------------------------
    // Kakariko Village and Graveyard
    { RC_KAK_ANJU_AS_CHILD, {
        "Catch Anju's escaped cuccos as a child in the daytime and throw them back into the pen.",
        "As a child in the daytime, find all of Anju's loose cuccos around Kakariko (one is behind a "
        "fence you have to climb, one is in a crate) and toss them into the pen near her." } },
    { RC_KAK_ANJU_AS_ADULT, {
        "Talk to Anju as an adult in the daytime.",
        "As an adult in the daytime, talk to Anju near the cucco pen in Kakariko." } },
    { RC_KAK_MAN_ON_ROOF, {
        "Get onto the roof of Impa's house.",
        "As an adult, Hookshot onto the roof of Impa's house and talk to the man sitting there. (A child "
        "can also get there with a tricky jump from the top of the watchtower.)" } },
    { RC_KAK_IMPAS_HOUSE_FREESTANDING_POH, {
        "Get into the cow's room at the back of Impa's house from outside.",
        "Reach the ledge at the back of Impa's house. As a child in the daytime, carry a cucco up high "
        "and glide over to it; as an adult, Hookshot onto Impa's roof and drop to it. Go through the "
        "opening into the back room and take the item." } },
    { RC_KAK_WINDMILL_FREESTANDING_POH, {
        "Inside the windmill, the item sits on a ledge on the far side. A child can fetch it with the "
        "Boomerang, and an adult can ride up to it.",
        "As a child, stand inside the windmill and throw the Boomerang to fetch the item from the ledge. "
        "As an adult, ride the turning platform up and jump across to the ledge." } },
    { RC_KAK_OPEN_GROTTO_CHEST, {
        "Look behind the fences near the back of the village.",
        "Kakariko has an open grotto behind a fence near the back of the village. Get behind the fence, "
        "drop into the hole and open the chest." } },
    { RC_KAK_REDEAD_GROTTO_CHEST, {
        "Bomb the hidden spot near the village. Be ready to fight two ReDeads.",
        "Open the hidden grotto with a bomb. Inside, defeat both ReDeads (don't let them grab you; the "
        "Sun's Song freezes them). The chest appears when they are gone." } },
    { RC_KAK_SHOOTING_GALLERY_REWARD, {
        "As an adult, play the shooting gallery in Kakariko with the Bow.",
        "As an adult with the Bow, pay to play the shooting gallery in Kakariko. Hit every target in one "
        "round to win." } },
    { RC_KAK_10_GOLD_SKULLTULA_REWARD, {
        "Enter the House of Skulltula in Kakariko with 10 Gold Skulltula tokens.",
        "Collect 10 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed "
        "man." } },
    { RC_KAK_20_GOLD_SKULLTULA_REWARD, {
        "Enter the House of Skulltula in Kakariko with 20 tokens.",
        "Collect 20 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed "
        "child." } },
    { RC_KAK_30_GOLD_SKULLTULA_REWARD, {
        "Enter the House of Skulltula in Kakariko with 30 tokens.",
        "Collect 30 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed "
        "child." } },
    { RC_KAK_40_GOLD_SKULLTULA_REWARD, {
        "Enter the House of Skulltula in Kakariko with 40 tokens.",
        "Collect 40 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed "
        "child." } },
    { RC_KAK_50_GOLD_SKULLTULA_REWARD, {
        "Enter the House of Skulltula in Kakariko with 50 tokens.",
        "Collect 50 Gold Skulltula tokens, then go into the House of Skulltula and talk to the cursed "
        "child." } },
    { RC_KAK_GS_TREE, {
        "As a child at night, roll into the tree in the middle of Kakariko.",
        "As a child at night, roll into the tree near the village centre. A Gold Skulltula drops out; "
        "kill it and take the token." } },
    { RC_KAK_GS_WATCHTOWER, {
        "As a child at night, look at the watchtower ladder. You can hit it from the ground with the "
        "Slingshot or the Boomerang.",
        "As a child at night, the Gold Skulltula is on the watchtower. Kill it from below (Slingshot), "
        "then climb up and take the token, or use the Boomerang to do both." } },
    { RC_KAK_GS_HOUSE_UNDER_CONSTRUCTION, {
        "As a child at night, check the walls of the house that is being built.",
        "As a child at night, walk around the house under construction in Kakariko. The Gold Skulltula is"
        " on a wall. Hit it and take the token." } },
    { RC_KAK_GS_SKULLTULA_HOUSE, {
        "As a child at night, check the walls of the House of Skulltula.",
        "As a child at night, the Gold Skulltula is on the side of the House of Skulltula. Hit it and "
        "take the token." } },
    { RC_KAK_GS_GUARDS_HOUSE, {
        "As a child at night, check the walls of the guard's house.",
        "As a child at night, walk around the guard's house (the one with the cucco pen near it). The "
        "Gold Skulltula is on a wall. Hit it and take the token." } },
    { RC_KAK_GS_ABOVE_IMPAS_HOUSE, {
        "Look above Impa's house after dark as an adult.",
        "As an adult at night, the Gold Skulltula is on the wall above Impa's house. Climb up or Hookshot"
        " it, then take the token." } },
    { RC_KAK_TRADE_POCKET_CUCCO, {
        "Anju, the cucco lady in Kakariko, gives you an egg as an adult. Bring it back to her once it has"
        " hatched.",
        "As an adult, Anju gives you a Pocket Egg. Wait for it to hatch (a night passes), then show the "
        "Pocket Cucco to her for this check." } },
    { RC_KAK_TRADE_ODD_MUSHROOM, {
        "Take the Odd Mushroom to the potion shop at the back of Kakariko.",
        "As an adult, go into the back entrance of the Kakariko potion shop and give the Odd Mushroom to "
        "the old woman." } },
    { RC_KAK_IMPAS_HOUSE_COW, {
        "There is a cow inside Impa's house in Kakariko, and you will need Epona's Song for it.",
        "Walk into Impa's house through the front door and play Epona's Song next to the cow." } },
    { RC_GRAVEYARD_SHIELD_GRAVE_CHEST, {
        "As a child at night, pull back one of the gravestones in the graveyard.",
        "As a child at night, pull back the gravestones near the front of the graveyard. One opens a "
        "hole; drop in and open the chest." } },
    { RC_GRAVEYARD_HEART_PIECE_GRAVE_CHEST, {
        "Pull back a gravestone at night, then play a song inside.",
        "As a child at night, pull back the right gravestone and drop in. Inside, play the Sun's Song to "
        "make the chest appear." } },
    { RC_GRAVEYARD_ROYAL_FAMILYS_TOMB_CHEST, {
        "Open the royal tomb with Zelda's Lullaby, then light the torches inside.",
        "At the back of the graveyard, play Zelda's Lullaby on the Triforce mark. Inside the tomb, light "
        "the torches (Din's Fire or a lit Deku Stick) to make the chest appear." } },
    { RC_GRAVEYARD_FREESTANDING_POH, {
        "Get to the item from above: as an adult on a magic bean platform, or with the Longshot.",
        "Plant a magic bean in the graveyard soil as a child. As an adult, ride the platform to the ledge"
        " in the wall, break the crate there and take the item. The Longshot also reaches it." } },
    { RC_GRAVEYARD_DAMPE_GRAVEDIGGING_TOUR, {
        "As a child at night, pay Dampe for a gravedigging tour.",
        "As a child at night, talk to Dampe in the graveyard and pay for the tour. Point him at the soft "
        "spots of soil and keep trying until he digs up the prize." } },
    { RC_GRAVEYARD_HOOKSHOT_CHEST, {
        "As an adult, open Dampe's grave and follow his ghost through the tunnel.",
        "As an adult, pull back Dampe's gravestone (it has flowers on it) and drop in. Follow Dampe's "
        "ghost through the tunnels to the end without losing him, and open the chest there." } },
    { RC_GRAVEYARD_DAMPE_RACE_FREESTANDING_POH, {
        "Race Dampe's ghost again in his tomb, faster this time.",
        "As an adult, race Dampe's ghost through his tomb a second time and reach the end in under a "
        "minute. The item is waiting at the finish." } },
    { RC_GRAVEYARD_GS_WALL, {
        "As a child at night, look at the walls of the graveyard. You will need the Boomerang to reach "
        "it.",
        "As a child at night, find the Gold Skulltula on the graveyard wall and use the Boomerang to kill"
        " it and bring back the token." } },
    { RC_GRAVEYARD_GS_BEAN_PATCH, {
        "There is a soil patch in the graveyard, so bring some bugs in a bottle.",
        "Release bugs from a bottle on the graveyard's soft soil. Kill the Gold Skulltula that comes out "
        "and take the token." } },

    // ---------------------------------------------------------------------------------------------------------
    // Death Mountain Trail, Goron City, Crater
    { RC_DMT_CHEST, {
        "Look at the walls of the trail just above Kakariko. You will need explosives or the Megaton "
        "Hammer to break in.",
        "On Death Mountain Trail, blow up the cracked wall near the start of the trail. Behind it is the "
        "chest." } },
    { RC_DMT_FREESTANDING_POH, {
        "Above the entrance to Dodongo's Cavern there is a ledge.",
        "Climb the trail past Dodongo's Cavern. The item sits on a ledge above the cavern entrance; drop "
        "down to it from the path above (a child takes a little damage)." } },
    { RC_DMT_STORMS_GROTTO_CHEST, {
        "Near the top of the trail there is a ring of rocks. You need the Song of Storms.",
        "Near the top of Death Mountain Trail, stand in the circle of rocks and play the Song of Storms. "
        "Drop into the hole and open the chest." } },
    { RC_DMT_COW_GROTTO_COW, {
        "Break a rock near the top of the trail to find a hidden grotto. You will need Epona's Song for "
        "the cow inside.",
        "Near the top of Death Mountain Trail, break the rock that hides a grotto. Inside, play Epona's "
        "Song next to the cow." } },
    { RC_DMT_GS_NEAR_KAK, {
        "Blow up the wall near the Kakariko gate and look up.",
        "Just inside Death Mountain Trail, break the bombable wall. The Gold Skulltula is above; kill it "
        "and take the token (Boomerang or Hookshot help)." } },
    { RC_DMT_GS_BEAN_PATCH, {
        "The soil patch is near Dodongo's Cavern, under a rock you must move first.",
        "Clear the rock off the soil patch near Dodongo's Cavern (bomb it, or lift it with the Goron's "
        "Bracelet), then release bugs on the soil. Kill the Gold Skulltula that comes out." } },
    { RC_DMT_GS_ABOVE_DODONGOS_CAVERN, {
        "As an adult at night, look above the entrance to Dodongo's Cavern. You will need the Megaton "
        "Hammer.",
        "As an adult at night, smash the rock near the top of Dodongo's Cavern's entrance with the "
        "Hammer. The Gold Skulltula is behind it." } },
    { RC_DMT_GS_FALLING_ROCKS_PATH, {
        "As an adult at night, climb the trail toward the summit. You may need the Megaton Hammer.",
        "As an adult at night, follow the upper path where rocks fall. Smash the rock in the way with the"
        " Hammer to reach the Gold Skulltula." } },
    { RC_GC_DARUNIAS_JOY, {
        "As a child, play a happy song for Darunia in his room.",
        "As a child, open Darunia's door in Goron City with Zelda's Lullaby, then play Saria's Song to "
        "him." } },
    { RC_GC_ROLLING_GORON_AS_CHILD, {
        "As a child, a Goron rolls around an upper floor of Goron City. You will need explosives to stop "
        "him.",
        "As a child, wait for the rolling Goron on the upper floors of Goron City and throw or drop a "
        "bomb in his path to stop him, then talk to him." } },
    { RC_GC_ROLLING_GORON_AS_ADULT, {
        "As an adult, a Goron rolls around Goron City. You will need explosives to stop him.",
        "As an adult, stop the rolling Goron in Goron City with a bomb or Bombchu in its path, then talk "
        "to it." } },
    { RC_GC_MEDIGORON, {
        "Medigoron's room is hidden behind a wall on the middle floor of Goron City. Come as an adult "
        "with plenty of rupees.",
        "As an adult, blow up the cracked wall on the middle floor of Goron City (or use the Hammer). "
        "Inside, talk to Medigoron and pay his price." } },
    { RC_GC_MAZE_LEFT_CHEST, {
        "Use the Megaton Hammer or the Silver Gauntlets in the boulder maze.",
        "Go to the boulder maze on the top floor of Goron City. Smash (Hammer) or lift (Silver Gauntlets)"
        " the rocks blocking the left side to reach the chest." } },
    { RC_GC_MAZE_CENTER_CHEST, {
        "Break your way through the boulder maze on the top floor of Goron City, using explosives or the "
        "Megaton Hammer.",
        "In the boulder maze on the top floor of Goron City, blow up or smash the rocks around the centre"
        " to reach the chest." } },
    { RC_GC_MAZE_RIGHT_CHEST, {
        "Break your way through the boulder maze on the top floor of Goron City, using explosives or the "
        "Megaton Hammer.",
        "In the boulder maze on the top floor of Goron City, blow up or smash the rocks on the right side"
        " to reach the chest." } },
    { RC_GC_POT_FREESTANDING_POH, {
        "As a child, light the torches on the bottom floor so the big urn spins, then drop a bomb into "
        "it.",
        "As a child, light the torches at the bottom of Goron City (a lit Deku Stick from Darunia's room "
        "works) to make the urn in the middle spin. Drop a bomb into it at the right time until this "
        "prize comes out." } },
    { RC_GC_GS_BOULDER_MAZE, {
        "As a child, break the rocks in the boulder maze on the top floor of Goron City.",
        "As a child, break the boulders in the top-floor maze of Goron City with explosives. The Gold "
        "Skulltula is in the maze." } },
    { RC_GC_GS_CENTER_PLATFORM, {
        "Look at the middle of Goron City as an adult.",
        "As an adult, the Gold Skulltula is on the platform in the centre of Goron City. Attack it and "
        "take the token." } },
    { RC_DMC_WALL_FREESTANDING_POH, {
        "From the entrance to the crater, the item is in an alcove in the wall nearby.",
        "Enter Death Mountain Crater from the trail. Climb down the wall near the entrance into the "
        "alcove with the item. Wear the Goron Tunic so the heat doesn't hurt you." } },
    { RC_DMC_VOLCANO_FREESTANDING_POH, {
        "Grow a magic bean in the crater, then ride its platform as an adult.",
        "Plant a magic bean in the soil near the crater entrance as a child. As an adult, ride the "
        "platform over the lava to the item on the volcano." } },
    { RC_DMC_UPPER_GROTTO_CHEST, {
        "Look near the crater's upper entrance. You will need explosives or the Megaton Hammer to open "
        "the grotto.",
        "Near the upper entrance of Death Mountain Crater, blow up the rock that hides a grotto. Drop in "
        "and open the chest." } },
    { RC_DMC_GS_CRATE, {
        "As a child, look for crates near the bottom of the crater.",
        "As a child, break the crates in the lower part of Death Mountain Crater. A Gold Skulltula is "
        "inside one." } },
    { RC_DMC_GS_BEAN_PATCH, {
        "The crater has a soil patch near its upper entrance, so bring some bugs in a bottle.",
        "Release bugs from a bottle on the soft soil in Death Mountain Crater. Kill the Gold Skulltula "
        "that comes out and take the token." } },

    // ---------------------------------------------------------------------------------------------------------
    // Zora's River, Domain, Fountain
    { RC_ZR_MAGIC_BEAN_SALESMAN, {
        "Talk to the man near the start of Zora's River as a child.",
        "As a child, talk to the bean salesman by the entrance to Zora's River and pay his price." } },
    { RC_ZR_OPEN_GROTTO_CHEST, {
        "Look on the high ground in Zora's River.",
        "Climb to the upper area of Zora's River. There is an open grotto on top; drop in and open the "
        "chest." } },
    { RC_ZR_NEAR_OPEN_GROTTO_FREESTANDING_POH, {
        "The item sits on a pillar near the open grotto in Zora's River. You can fetch it with the "
        "Boomerang or make a careful jump.",
        "Near the open grotto in Zora's River, the item sits on a pillar. Throw the Boomerang to fetch "
        "it, or jump over to it." } },
    { RC_ZR_NEAR_DOMAIN_FREESTANDING_POH, {
        "It's up near the entrance to Zora's Domain, on a ledge across the water.",
        "Near the waterfall at the end of Zora's River, jump across the stepping stones to the ledge (a "
        "child may need to get up from the upper path), or fetch it with the Boomerang." } },
    { RC_ZR_FROGS_OCARINA_GAME, {
        "As a child, play every song you know to the frogs in Zora's River, then play their game.",
        "As a child, stand on the log in Zora's River and play each of your songs to the frogs. Once they"
        " have heard them all they start a note game: play the note shown by each frog that jumps." } },
    { RC_ZR_FROGS_IN_THE_RAIN, {
        "Play the Song of Storms on the frogs' log as a child.",
        "As a child, stand on the log in Zora's River and play the Song of Storms to the frogs." } },
    { RC_ZR_GS_TREE, {
        "As a child, roll into the tree near the start of Zora's River.",
        "As a child, roll into the tree near the entrance to Zora's River. Kill the Gold Skulltula that "
        "falls and take the token." } },
    { RC_ZR_GS_LADDER, {
        "As a child at night, check the ladder in Zora's River.",
        "As a child at night, the Gold Skulltula is on the ladder up to the high ground. Kill it and take"
        " the token." } },
    { RC_ZR_GS_ABOVE_BRIDGE, {
        "As an adult at night, look above the bridge in Zora's River. You will need the Hookshot.",
        "As an adult at night, the Gold Skulltula is on the wall above the bridge. Hookshot it and pull "
        "in the token." } },
    { RC_ZR_GS_NEAR_RAISED_GROTTOS, {
        "As an adult at night, look near the two raised grottos in Zora's River. You will need the "
        "Hookshot.",
        "As an adult at night, the Gold Skulltula is on the wall by the raised grottos. Hookshot it and "
        "pull in the token." } },
    { RC_ZD_DIVING_MINIGAME, {
        "As a child, play the Zoras' diving game at the top of the waterfall in Zora's Domain.",
        "As a child, talk to the Zora at the top of the waterfall in Zora's Domain and pay. Collect all "
        "the rupees that drop into the water before the time is up." } },
    { RC_ZD_CHEST, {
        "As a child, light all of the torches around Zora's Domain with a burning Deku Stick.",
        "As a child, light a Deku Stick on one of the torches in Zora's Domain and run around lighting "
        "all of the unlit torches before the stick burns out. A chest appears when they are all lit." } },
    { RC_ZD_KING_ZORA_THAWED, {
        "As an adult, thaw King Zora with Blue Fire.",
        "As an adult, catch Blue Fire in a bottle (there is some in the Ice Cavern) and pour it on King "
        "Zora to thaw him, then talk to him." } },
    { RC_ZD_GS_FROZEN_WATERFALL, {
        "As an adult at night, look at the frozen waterfall in Zora's Domain.",
        "As an adult at night, the Gold Skulltula is on the frozen waterfall. Use the Hookshot or "
        "Boomerang (or a magic spin attack) to get it." } },
    { RC_ZD_TRADE_PRESCRIPTION, {
        "Give King Zora the Prescription, after he is thawed.",
        "As an adult, with King Zora thawed, show him the Prescription and talk to him." } },
    { RC_ZF_ICEBERG_FREESTANDING_POH, {
        "As an adult, jump across the ice floes in Zora's Fountain.",
        "As an adult, jump across the ice in Zora's Fountain to the largest iceberg. The item is on it." } },
    { RC_ZF_BOTTOM_FREESTANDING_POH, {
        "The item is at the bottom of Zora's Fountain, so you will need the Iron Boots to sink down to "
        "it.",
        "As an adult, put on the Iron Boots in Zora's Fountain and sink to the floor. The item is on the "
        "bottom; watch your air." } },
    { RC_ZF_GS_TREE, {
        "As a child, roll into the tree in Zora's Fountain.",
        "As a child, roll into the tree in Zora's Fountain. Kill the Gold Skulltula that falls and take "
        "the token." } },
    { RC_ZF_GS_ABOVE_THE_LOG, {
        "As a child at night, look above the log in Zora's Fountain. You will need the Boomerang.",
        "As a child at night, the Gold Skulltula is on the wall above the log. Use the Boomerang to kill "
        "it and bring the token back." } },
    { RC_ZF_GS_HIDDEN_CAVE, {
        "As an adult at night, find the silver rock in Zora's Fountain that hides a cave. You will need "
        "the Silver Gauntlets and explosives.",
        "As an adult at night, lift the silver rock in Zora's Fountain with the Silver Gauntlets and blow"
        " up (or smash) the wall behind it. Climb up inside the cave and kill the Gold Skulltula; a "
        "thrown bomb or the Hookshot works." } },

    // ---------------------------------------------------------------------------------------------------------
    // Lake Hylia
    { RC_LH_UNDERWATER_ITEM, {
        "As a child, dive in the water near the lake's entrance. You will need the Silver Scale to reach "
        "the bottom.",
        "As a child, dive into the water in Lake Hylia (the Silver Scale lets you go deep) and grab the "
        "item on the bottom." } },
    { RC_LH_SUN, {
        "As an adult, stand on the island and shoot at the sun at dawn with the Bow.",
        "As an adult with the Bow, get to the island in Lake Hylia (after the water is back, or via the "
        "scarecrow). At sunrise, aim at the sun and shoot. A fire item falls onto the island." } },
    { RC_LH_FREESTANDING_POH, {
        "Get onto the roof of the Lakeside Laboratory. A bean or the scarecrow can help.",
        "As an adult, ride the magic bean platform (plant it near the lab as a child) or Hookshot the "
        "scarecrow (Scarecrow's Song) to reach the top of the lab and take the item." } },
    { RC_LH_LAB_DIVE, {
        "Dive to the bottom of the Lakeside Laboratory's pool. You will need the Golden Scale.",
        "With the Golden Scale, dive to the bottom of the pool inside the Lakeside Laboratory, then talk "
        "to the scientist." } },
    { RC_LH_CHILD_LOACH_1, {
        "Catch the Hylian Loach in the fishing pond.",
        "Rent a rod at the fishing pond. The Loach is a large spotted fish that hides near the bottom; a "
        "sinking lure and patience help." } },
    { RC_LH_GS_BEAN_PATCH, {
        "Lake Hylia has a soil patch near the laboratory, so bring some bugs in a bottle.",
        "Release bugs from a bottle on the soft soil near the Lakeside Laboratory. Kill the Gold "
        "Skulltula and take the token." } },
    { RC_LH_GS_LAB_WALL, {
        "As a child at night, look at the walls of the Lakeside Laboratory. You will need the Boomerang.",
        "As a child at night, the Gold Skulltula is on the lab's wall. Use the Boomerang to kill it and "
        "bring back the token." } },
    { RC_LH_GS_SMALL_ISLAND, {
        "As a child at night, swim to the small island in Lake Hylia.",
        "As a child at night, swim out to the small island in the lake. The Gold Skulltula is there; kill"
        " it and take the token." } },
    { RC_LH_GS_TREE, {
        "As an adult at night, look at the tall tree on the island. You will need the Longshot.",
        "As an adult at night, the Gold Skulltula is high in the tree on the lake island. Only the "
        "Longshot reaches it." } },
    { RC_LH_GS_LAB_CRATE, {
        "Sink to the bottom of the lab's pool with the Iron Boots.",
        "As an adult, wear the Iron Boots in the lab's pool and break the crate at the bottom (Hookshot "
        "it). A Gold Skulltula is inside." } },

    // ---------------------------------------------------------------------------------------------------------
    // Gerudo Valley, Fortress, Wasteland, Colossus
    { RC_GV_WATERFALL_FREESTANDING_POH, {
        "As a child, carry the cucco from the valley entrance and glide down to it. You can also swim up "
        "to it from the river.",
        "As a child, pick up the cucco near the start of Gerudo Valley, jump off toward the waterfall and"
        " glide down to the ledge behind it. Without a cucco, drop into the river and swim up to the "
        "alcove (you need a scale) and climb in." } },
    { RC_GV_CRATE_FREESTANDING_POH, {
        "As a child, glide down with the cucco from the valley entrance. As an adult, the Longshot "
        "reaches it.",
        "As a child, carry the cucco from the start of Gerudo Valley and glide down to the ledge with the"
        " crate, then roll into the crate. As an adult, Longshot over to the ledge." } },
    { RC_GV_CHEST, {
        "Smash the rocks in front of the tent area with the Megaton Hammer as an adult.",
        "As an adult, cross the bridge in Gerudo Valley. Smash the boulders on the ledge with the Megaton"
        " Hammer to reach the chest." } },
    { RC_GV_COW, {
        "As a child, glide down with a cucco to the stream below the valley entrance. You will need "
        "Epona's Song for the cow there.",
        "As a child, pick up the cucco near the start of Gerudo Valley and glide down to the stream area "
        "where the cow is. Play Epona's Song next to it." } },
    { RC_GV_GS_SMALL_BRIDGE, {
        "As a child at night, look under the small bridge near the valley's entrance. You will need the "
        "Boomerang.",
        "As a child at night, look under the small wooden bridge near the start of Gerudo Valley. Use the"
        " Boomerang to kill the Gold Skulltula and bring back the token." } },
    { RC_GV_GS_BEAN_PATCH, {
        "There's a soil patch by the river in Gerudo Valley.",
        "Get down to the river in Gerudo Valley, release bugs on the soft soil there, and kill the Gold "
        "Skulltula." } },
    { RC_GV_GS_BEHIND_TENT, {
        "As an adult at night, look behind the carpenters' tent. You will need the Hookshot.",
        "As an adult at night, walk behind the carpenters' tent across the bridge. Hookshot the Gold "
        "Skulltula on the wall and pull in the token." } },
    { RC_GV_GS_PILLAR, {
        "As an adult at night, look at the stone pillar near the carpenters' tent. You will need the "
        "Hookshot.",
        "As an adult at night, find the Gold Skulltula on the rock pillar on the far side of the bridge "
        "and use the Hookshot on it." } },
    { RC_GV_TRADE_SAW, {
        "Give the Poacher's Saw to the head carpenter in Gerudo Valley.",
        "As an adult, take the Poacher's Saw to the carpenter boss by the tent across the bridge in "
        "Gerudo Valley." } },
    { RC_GF_CHEST, {
        "As an adult, climb onto the roof of the fortress. The Hookshot or Longshot makes this easier.",
        "As an adult, get to the top of the Gerudo Fortress (Hookshot onto the roof edges, or Longshot "
        "across). The chest is on the very top." } },
    { RC_GF_HBA_1000_POINTS, {
        "As an adult in the daytime, play horseback archery at the fortress with Epona and the Bow.",
        "As an adult with the Gerudo membership card, Epona and the Bow, pay to play horseback archery "
        "and score at least 1000 points." } },
    { RC_GF_HBA_1500_POINTS, {
        "Play horseback archery at the fortress and get a very high score.",
        "As an adult, play horseback archery and score 1500 points. Shoot the pots and aim for the inner "
        "rings of the targets." } },
    { RC_GF_GS_TOP_FLOOR, {
        "As an adult at night, climb high up the Gerudo Fortress.",
        "As an adult at night, the Gold Skulltula is on the top part of the fortress. Climb up there and "
        "kill it." } },
    { RC_GF_HBA_RANGE_GS, {
        "As an adult at night, look at the target posts at the horseback archery range.",
        "As an adult at night, the Gold Skulltula is on a post at the archery range. Use the Hookshot or "
        "Boomerang to kill it." } },
    { RC_WASTELAND_CHEST, {
        "Find the building in the middle of the Haunted Wasteland and light its torches.",
        "In the Haunted Wasteland, follow the flags to the stone building. Go down into it and light the "
        "torches (Din's Fire) to make the chest appear." } },
    { RC_WASTELAND_BOMBCHU_SALESMAN, {
        "Reach the man on the flying carpet in the Haunted Wasteland.",
        "In the Haunted Wasteland, cross the sand river (with the Hover Boots or a long jump) and find "
        "the man on the carpet, then pay him." } },
    { RC_COLOSSUS_FREESTANDING_POH, {
        "Grow a magic bean at the colossus and ride the platform as an adult.",
        "Plant a magic bean in the soil at Desert Colossus as a child. As an adult, ride the platform to "
        "the ledge with the item." } },
    { RC_COLOSSUS_GS_TREE, {
        "As an adult at night, look up into the trees at Desert Colossus. You will need the Hookshot.",
        "As an adult at night, find the Gold Skulltula in a tree at the colossus and use the Hookshot on "
        "it." } },
    { RC_COLOSSUS_GS_HILL, {
        "As an adult at night, look at the sandy hill at the colossus. You can reach it with the Longshot"
        " or from the bean platform.",
        "As an adult at night, the Gold Skulltula is on a hill at the colossus. Reach it with the "
        "Longshot or from the magic bean platform." } },
    { RC_COLOSSUS_GS_BEAN_PATCH, {
        "Desert Colossus has a soil patch, so bring some bugs in a bottle.",
        "Release bugs from a bottle on the soft soil at Desert Colossus and kill the Gold Skulltula." } },
    { RC_COLOSSUS_DEKU_SCRUB_GROTTO_FRONT, {
        "Lift the silver rock at the colossus with the Silver Gauntlets.",
        "As an adult with the Silver Gauntlets, lift the large silver rock at Desert Colossus. Drop into "
        "the grotto, stun the scrubs and talk to them to buy." } },
    { RC_COLOSSUS_DEKU_SCRUB_GROTTO_REAR, {
        "Lift the silver rock at the colossus with the Silver Gauntlets.",
        "As an adult with the Silver Gauntlets, lift the large silver rock at Desert Colossus. Drop into "
        "the grotto, stun the scrubs and talk to them to buy." } },

    // ---------------------------------------------------------------------------------------------------------
    // Songs and special rewards
    { RC_SONG_FROM_IMPA, {
        "Talk to Impa in the castle courtyard after meeting Zelda.",
        "As a child, after meeting Zelda with her letter in hand, Impa teaches you this as you leave." } },
    { RC_SONG_FROM_MALON, {
        "Talk to Malon at Lon Lon Ranch as a child while holding your ocarina.",
        "As a child in the daytime, talk to Malon in the ranch corral with the ocarina." } },
    { RC_SONG_FROM_SARIA, {
        "Go through the maze in the Sacred Forest Meadow as a child.",
        "As a child, go through the Lost Woods to the Sacred Forest Meadow, get through the maze and talk"
        " to Saria at the top." } },
    { RC_SONG_FROM_WINDMILL, {
        "Play a song for the man in the Kakariko windmill as an adult.",
        "As an adult, go into the windmill in Kakariko and play the Song of Time to the man there." } },
    { RC_SONG_FROM_ROYAL_FAMILYS_TOMB, {
        "Go deep into the royal tomb in the graveyard.",
        "Open the royal tomb with Zelda's Lullaby, go through it (light torches, defeat enemies) and read"
        " the stone at the end." } },
    { RC_SHEIK_IN_FOREST, {
        "Visit the Sacred Forest Meadow as an adult.",
        "As an adult, go through the Sacred Forest Meadow maze to the top, where Sheik is waiting." } },
    { RC_SHEIK_IN_CRATER, {
        "Enter Death Mountain Crater as an adult.",
        "As an adult, go into Death Mountain Crater and walk toward the Fire Temple, and Sheik will "
        "appear." } },
    { RC_SHEIK_IN_ICE_CAVERN, {
        "Go through the Ice Cavern as an adult.",
        "As an adult, clear the Ice Cavern all the way to its last room, where Sheik appears." } },
    { RC_SHEIK_AT_COLOSSUS, {
        "Reach Desert Colossus as an adult.",
        "As an adult, cross the Haunted Wasteland and walk into Desert Colossus, and Sheik will appear." } },
    { RC_SHEIK_IN_KAKARIKO, {
        "Visit Kakariko as an adult after getting the first three medallions.",
        "As an adult with the Forest, Fire and Water Medallions, walk into Kakariko Village." } },
    { RC_SHEIK_AT_TEMPLE, {
        "Visit the Temple of Time as an adult with the Forest Medallion.",
        "As an adult with the Forest Medallion, walk into the Temple of Time." } },

    // ---------------------------------------------------------------------------------------------------------
    // Deku Tree
    { RC_DEKU_TREE_MAP_CHEST, {
        "Look in the big main room.",
        "The chest is in the lobby of the Deku Tree, on the ground floor." } },
    { RC_DEKU_TREE_SLINGSHOT_CHEST, {
        "Climb to the first upper floor of the Deku Tree, go through the door and defeat the scrub "
        "inside.",
        "Climb the vines to the second floor and go through the door. Hit the Deku Scrub by reflecting "
        "its nut with your shield, then open the chest." } },
    { RC_DEKU_TREE_SLINGSHOT_ROOM_SIDE_CHEST, {
        "In the room where you fought the scrub, climb up.",
        "In the Slingshot room, climb the vines on the wall to a ledge; the chest is there." } },
    { RC_DEKU_TREE_COMPASS_CHEST, {
        "Near the top of the tree, burn the webs or light the torches.",
        "Go to the top floor of the Deku Tree. In the room off the walkway, the chest is in the open." } },
    { RC_DEKU_TREE_COMPASS_ROOM_SIDE_CHEST, {
        "In the compass room, burn the web on the wall.",
        "In the compass room, light a Deku Stick on the torch and burn the web on the wall. The chest is "
        "behind it." } },
    { RC_DEKU_TREE_BASEMENT_CHEST, {
        "Drop through the web in the lobby to reach the basement. Light the torches to open the way.",
        "Burn or break the web on the lobby floor and fall into the basement. Light the torches with a "
        "Deku Stick to open the gate and reach the chest." } },
    { RC_DEKU_TREE_GS_COMPASS_ROOM, {
        "Look at the vines in the compass room.",
        "In the compass room, the Gold Skulltula is on the vine wall. Kill it and take the token." } },
    { RC_DEKU_TREE_GS_BASEMENT_VINES, {
        "Look up at the vines in the basement.",
        "In the Deku Tree basement, kill the Gold Skulltula on the vines (Slingshot, Boomerang or sword "
        "from a jump) and take the token." } },
    { RC_DEKU_TREE_GS_BASEMENT_GATE, {
        "This Gold Skulltula is by the gate in the Deku Tree's basement.",
        "In the basement, the Gold Skulltula is near the gate; kill it and grab the token." } },
    { RC_DEKU_TREE_GS_BASEMENT_BACK_ROOM, {
        "Go deeper into the basement, where you will need to burn a web and bomb a wall. Bring the "
        "Boomerang for the Skulltula itself.",
        "In the lower basement, burn the web, bomb the cracked wall and enter the back room. Use the "
        "Boomerang to get the Gold Skulltula high on the wall." } },

    // ---------------------------------------------------------------------------------------------------------
    // Dodongo's Cavern
    { RC_DODONGOS_CAVERN_MAP_CHEST, {
        "Blow up a wall in the big main room.",
        "In the big main room of Dodongo's Cavern, bomb the cracked wall near the entrance. The chest is "
        "behind it." } },
    { RC_DODONGOS_CAVERN_COMPASS_CHEST, {
        "Go through the room with the Armos statues near the start.",
        "From the main room, go through the door to the statue room. Defeat or avoid the Armos and open "
        "the chest." } },
    { RC_DODONGOS_CAVERN_BOMB_BAG_CHEST, {
        "Climb the stairs and cross the bridges on the upper floor.",
        "On the upper floor of Dodongo's Cavern, cross the walkways to the end. The chest is past the "
        "Lizalfos room." } },
    { RC_DODONGOS_CAVERN_END_OF_BRIDGE_CHEST, {
        "On the upper floor, look at the end of the bridge over the main room. You will need explosives.",
        "On the upper floor, walk to the end of the bridge over the main room. Blow up the rock wall "
        "there to reach the chest." } },
    { RC_DODONGOS_CAVERN_BOSS_ROOM_CHEST, {
        "After the boss room, look for a chest.",
        "In the room above King Dodongo's lair, the chest sits in the room before you drop down to the "
        "boss." } },

    // ---------------------------------------------------------------------------------------------------------
    // Bottom of the Well (child only)
    { RC_BOTTOM_OF_THE_WELL_LENS_OF_TRUTH_CHEST, {
        "As a child, drop into the hole in the well's basement and defeat the boss there.",
        "As a child, find the hole into the well's lowest level. Defeat the Dead Hand there; the chest "
        "appears afterwards." } },
    { RC_BOTTOM_OF_THE_WELL_INVISIBLE_CHEST, {
        "Use the Lens of Truth in the Dead Hand's room.",
        "In the Dead Hand's room, use the Lens of Truth to find the invisible chest." } },
    { RC_BOTTOM_OF_THE_WELL_COMPASS_CHEST, {
        "The Lens of Truth shows the way through the walls.",
        "Use the Lens of Truth near the centre room of the well to find the hidden passages, then reach "
        "the chest." } },

    // ---------------------------------------------------------------------------------------------------------
    // Forest Temple
    { RC_FOREST_TEMPLE_FIRST_ROOM_CHEST, {
        "Look up in the first room of the Forest Temple. You will need the Hookshot.",
        "In the first room of the Forest Temple, Hookshot up to the tree branch and drop onto the ledge "
        "with the chest." } },
    { RC_FOREST_TEMPLE_FIRST_STALFOS_CHEST, {
        "Defeat the Stalfos in the room off the lobby.",
        "Go through the door on the left side of the lobby and defeat the Stalfos, and the chest will "
        "appear." } },
    { RC_FOREST_TEMPLE_WELL_CHEST, {
        "Drain the water in the courtyard, then go down the well.",
        "Hit the switch that drains the well in the east courtyard (it's in a room above). Then go down "
        "into the well; the chest is at the bottom." } },
    { RC_FOREST_TEMPLE_BOW_CHEST, {
        "In the upper west side, defeat the Stalfos.",
        "Go up into the west area of the temple, through the twisted hallway. Defeat the Stalfos in the "
        "room to make the chest appear." } },
    { RC_FOREST_TEMPLE_BOSS_KEY_CHEST, {
        "Shoot the eye switch to fix the hallway, then follow it.",
        "Use the Bow to shoot the eye above the door to straighten the twisted hallway, then cross it to "
        "the chest." } },

    // ---------------------------------------------------------------------------------------------------------
    // Ice Cavern
    { RC_ICE_CAVERN_IRON_BOOTS_CHEST, {
        "Go to the last room of the Ice Cavern and defeat the White Wolfos.",
        "Get through the Ice Cavern to the last room, defeat the White Wolfos and open the chest." } },
    { RC_ICE_CAVERN_MAP_CHEST, {
        "Melt the red ice in the map room with Blue Fire.",
        "Catch Blue Fire in a bottle from the cavern and pour it on the red ice around the chest." } },
    { RC_ICE_CAVERN_COMPASS_CHEST, {
        "Melt the red ice with Blue Fire.",
        "Catch Blue Fire in a bottle and pour it on the red ice in the compass room." } },
    { RC_ICE_CAVERN_FREESTANDING_POH, {
        "In the compass room, melt the red ice.",
        "Pour Blue Fire on the red ice in the compass room to free the item." } },

    // ---------------------------------------------------------------------------------------------------------
    // Later dungeons (first batch)
    { RC_FIRE_TEMPLE_SCARECROW_CHEST, {
        "High in the Fire Temple, a scarecrow appears if you play its song, and you can Hookshot to it.",
        "Teach the Scarecrow's Song at Lake Hylia first. Near the top of the Fire Temple, play it where "
        "the path seems to end; a scarecrow appears. Hookshot to it to reach the chest." } },
    { RC_FIRE_TEMPLE_MEGATON_HAMMER_CHEST, {
        "Climb to the top floors of the Fire Temple and defeat the Flare Dancer there.",
        "Work your way to the top of the Fire Temple. Defeat the Flare Dancer (hit it once its flames go "
        "out; the Hookshot knocks it out of its fire). The way on to the chest opens." } },
    { RC_WATER_TEMPLE_LONGSHOT_CHEST, {
        "Find the misty room with the lone tree and defeat your shadow.",
        "Reach the room with the tree on a small island in shallow water. Defeat Dark Link (Din's Fire or"
        " the Megaton Hammer make it much easier). The door behind leads to the chest." } },
    { RC_WATER_TEMPLE_RIVER_CHEST, {
        "Follow the river room with whirlpools. Shoot the eye switch with the Bow.",
        "Ride the current in the river room (Iron Boots on to walk the bottom, off to swim), avoiding the"
        " whirlpools. At the end, shoot the eye switch with an arrow to open the gate to the chest." } },
    { RC_SHADOW_TEMPLE_HOVER_BOOTS_CHEST, {
        "Use the Lens of Truth to find the way in the first area, then defeat the Dead Hand.",
        "In the first part of the Shadow Temple, use the Lens of Truth to find the fake walls. Reach the "
        "room with the Dead Hand and defeat it; the chest appears." } },
    { RC_SPIRIT_TEMPLE_SILVER_GAUNTLETS_CHEST, {
        "Go up the child side of the Spirit Temple and defeat the Iron Knuckle at the end.",
        "As a child, go through the crawl space side of the Spirit Temple to the top. Defeat the Iron "
        "Knuckle, then walk out onto the statue's hand outside to the chest." } },
    { RC_SPIRIT_TEMPLE_MIRROR_SHIELD_CHEST, {
        "Go up the adult side of the Spirit Temple and defeat the Iron Knuckle near the top.",
        "As an adult (Silver Gauntlets move the block at the start), climb the adult side of the Spirit "
        "Temple. Defeat the Iron Knuckle, then go out onto the statue's other hand to the chest." } },
    { RC_GERUDO_TRAINING_GROUND_HIDDEN_CEILING_CHEST, {
        "Use the Lens of Truth in the room with the high ledge.",
        "In the Gerudo Training Ground, use the Lens of Truth in each room and look up at the ledges, "
        "since one of them hides a chest. Reach it with the Hookshot or a jump." } },
    { RC_GERUDO_TRAINING_GROUND_EYE_STATUE_CHEST, {
        "Shoot the eye statues with the Bow.",
        "In the room with the eye statues, shoot each eye with an arrow. When all are hit, the chest "
        "appears." } },
    { RC_GANONS_CASTLE_LIGHT_TRIAL_LULLABY_CHEST, {
        "Play a song in the Light Trial.",
        "In the Light Trial, play Zelda's Lullaby in the room with the Triforce mark to make the chest "
        "appear." } },
    { RC_GANONS_CASTLE_SPIRIT_TRIAL_INVISIBLE_CHEST, {
        "Use the Lens of Truth in the Spirit Trial.",
        "In the Spirit Trial, use the Lens of Truth to find the invisible chest." } },
    { RC_TOT_MASTER_SWORD, {
        "Open the Door of Time in the Temple of Time.",
        "With the Ocarina of Time and the three spiritual stones, play the Song of Time at the altar in "
        "the Temple of Time. Go through the open door and approach the pedestal." } },
    { RC_TOT_LIGHT_ARROWS_CUTSCENE, {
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
