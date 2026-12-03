import { MEGAS } from "./megas";

// The player's guide (/guide/): every chapter in English.
// The rules and numbers come from the firmware and the READMEs; when a rule changes
// there, change it here too. **bold** is the only markup inside a text.
export type L = { en: string };
const t = (en: string): L => ({ en });

function megaNames(): string {
  return MEGAS.map(mega => mega.tag ? `${mega.en} ${mega.tag}` : mega.en).join(", ");
}

export type Block =
  | { k: "p"; t: L }
  | { k: "h"; t: L }
  | { k: "list"; items: L[] }
  | { k: "steps"; items: L[] }
  | { k: "table"; head: L[]; rows: L[][]; tight?: boolean } // tight: short cells, no minimum width
  | { k: "tip"; t: L }
  | { k: "warn"; t: L }
  | { k: "shots"; items: { name: string; cap: L }[] }
  | { k: "swipes" }
  | { k: "links"; items: { t: L; href: string; local?: boolean }[] }
  | { k: "qa"; items: { q: L; a: L }[] };

export type Chapter = { id: string; title: L; lead: L; blocks: Block[] };

export const GUIDE_UI = {
  kicker: t("Player's guide"),
  title: t("How to play"),
  lead: t(
    "Everything the board can do, from the first egg to the League. Read it in order the first time; after that, jump to the chapter you need.",
  ),
  quick: t("The short version"),
  toc: t("Chapters"),
  top: t("Back to top"),
  home: t("Back to the home page"),
  // the swipe map of the "screens" chapter
  swipeUp: t("Swipe up: your pet's card"),
  swipeDown: t("Swipe down: settings"),
  swipeLeft: t("Swipe left: activities"),
  swipeRight: t("Swipe right: Pokédex"),
  swipeMain: t("Main screen"),
};

export const GUIDE_QUICK: { to: string; t: L; d: L }[] = [
  { to: "start", t: t("Install"), d: t("Copy the files to an SD card and flash the board from a browser.") },
  { to: "first", t: t("Hatch"), d: t("Pick a starter, tap the egg three times, set up Wi-Fi.") },
  { to: "care", t: t("Care"), d: t("Feed it, play, bathe it and turn the light off at night. All free.") },
  { to: "points", t: t("Play chess"), d: t("Real chess.com games earn the points that pay for everything else.") },
];

export const GUIDE: Chapter[] = [
  {
    id: "start",
    title: t("Before you start"),
    lead: t("What you need, and how to get the game onto the board. About fifteen minutes."),
    blocks: [
      {
        k: "list",
        items: [
          t("A **Waveshare ESP32-S3-Touch-AMOLED-1.75** board (standard or -G; the -B comes in its own case and the 1.75C is a different board)."),
          t("A **microSD card** formatted as FAT32. It holds the sprites, the farm, the album and the backups."),
          t("A USB-C cable and a computer with **Chrome or Edge**."),
          t("Optional: a 3.7 V battery (MX1.25 plug, check the polarity first), a small speaker, and the printed Poké Ball case with 3 M2×4 mm screws and 4 magnets (6×2 mm)."),
        ],
      },
      {
        k: "steps",
        items: [
          t("Download **tamapoke-sd.zip** from the latest release, unzip it and copy the **mons** folder to the root of the SD card (about 290 MB). Put the card in the board."),
          t("Open the **web installer** on the computer, plug the board in and press Install. No Arduino needed."),
          t("When it restarts you see the starter screen. Go on to the next chapter."),
        ],
      },
      {
        k: "links",
        items: [
          { t: t("Open the web installer"), href: "/web/", local: true },
          { t: t("Download the SD files"), href: "https://github.com/Mu-Muu/TamaPoke/releases/latest" },
        ],
      },
      { k: "warn", t: t("The card must be **FAT32**. If the board can't read it, it carries on without the card and leaves it untouched: format it as FAT32 on a computer and copy the files again.") },
      { k: "tip", t: t("Updating later is the same click in the web installer, and it keeps your game: only the program is replaced. Leave **Erase device** unticked.") },
    ],
  },
  {
    id: "first",
    title: t("The first ten minutes"),
    lead: t("A starter, an egg, your language and Wi-Fi."),
    blocks: [
      {
        k: "steps",
        items: [
          t("**Pick a starter**: Bulbasaur, Charmander or Squirtle. This choice only appears in a brand-new game."),
          t("**Hatch the egg**: tap it three times (or give the board a gentle shake). Left alone it hatches by itself after 3 minutes."),
          t("**Language**: the installer's firmware starts in English. Swipe down for settings and tap the language button to switch between the two languages: English and Português. The two small buttons under the clock switch between °C and °F and between a 24-hour and a 12-hour (AM/PM) clock."),
          t("**Wi-Fi**: in settings tap Wi-Fi. The board opens a hotspot called **TamaPoke**; join it with a phone and open **192.168.4.1**. Enter up to three networks (2.4 GHz only) and, if you play, your **chess.com username**. The clock takes your phone's time zone, and once online the board finds where it is from the connection for the weather; if the place is wrong, enter your **city** there too (add the state or country after a comma if the name is shared, like Springfield, IL)."),
        ],
      },
      { k: "tip", t: t("You start with **10 points**. Feeding, playing, bathing and sleeping never cost anything.") },
      {
        k: "list",
        items: [
          t("With three networks saved (say home, school and a phone hotspot) the board joins the strongest one it can see. On an iPhone hotspot turn on Maximize Compatibility. Public Wi-Fi with a sign-in page (airports, hotels) won't work, because the board can't accept it: use a phone hotspot there."),
          t("The Wi-Fi details stay on the board and are never shown again. Leave a field empty to keep what was saved; enter **-** to delete it."),
          t("Wi-Fi also sets the clock and brings the weather. Without it the pet still works; you just get no chess points."),
        ],
      },
    ],
  },
  {
    id: "screens",
    title: t("Finding your way"),
    lead: t("Everything starts from the main screen: four swipes, four buttons and the pet itself."),
    blocks: [
      { k: "swipes" },
      {
        k: "table",
        head: [t("On the main screen"), t("What it does")],
        rows: [
          [t("Tap the **points** at the top"), t("Opens the shop")],
          [t("**Long press** the pet"), t("Send it to the farm, or release it")],
          [t("**Feed**"), t("Berry (free), candy, medicine; fish and fruits when you have some")],
          [t("**Play**"), t("Cheers it up, costs a little energy")],
          [t("**Light**"), t("Puts it to sleep or wakes it")],
          [t("**Bath**"), t("Washes it and cleans up the poops")],
        ],
      },
      { k: "h", t: t("Touching the pet") },
      { k: "p", t: t("Tap to pet it, stroke back and forth, double tap to make it hop, poke its head or belly, tickle it (too much and it gets annoyed), drag it to walk, or draw a circle to spin it.") },
      { k: "h", t: t("Moving the board") },
      { k: "p", t: t("Tilt the board and it walks downhill. Lay it face down and it goes to sleep. Shake it hard and it gets dizzy.") },
      { k: "h", t: t("The PWR button") },
      {
        k: "list",
        items: [
          t("**Short press**: the screen turns off and the pet goes to sleep. Press again to wake it."),
          t("While the screen is off, **touching it does nothing**. That is on purpose, so it doesn't wake up in a pocket."),
          t("**Hold for about 4 seconds**: the board switches off completely (steps are not counted then)."),
        ],
      },
      {
        k: "shots",
        items: [
          { name: "card", cap: t("The pet's card") },
          { name: "activities", cap: t("Activities") },
          { name: "settings", cap: t("Settings") },
        ],
      },
    ],
  },
  {
    id: "care",
    title: t("Daily care"),
    lead: t("Four needs from 0 to 100. Keep them up and your friend stays healthy, happy and on time for its evolution."),
    blocks: [
      {
        k: "table",
        head: [t("Need"), t("How it drops"), t("How to raise it")],
        rows: [
          [t("**Food**"), t("The fastest: about 2 a minute while awake"), t("Feed a berry: +25, free")],
          [t("**Joy**"), t("About 1 a minute, faster when hungry or dirty"), t("Play: +25. Petting +5, stroking +8")],
          [t("**Energy**"), t("Slowly while awake; playing costs 10"), t("Sleep: it comes back in a few minutes")],
          [t("**Hygiene**"), t("About 1 a minute, much faster with poops around"), t("Bath: back to 100, poops gone")],
        ],
      },
      { k: "h", t: t("What goes wrong") },
      {
        k: "list",
        items: [
          t("A need at **10 or below** is a **care mistake** (at most one an hour). Each mistake delays evolution by 2 hours."),
          t("Two or more poops, being overweight, or a need at 20 or below can make it **sick**. Give medicine; every 2 hours sick is another mistake."),
          t("If it stays sick and awake for 10 minutes it takes a medicine from the bag by itself. It never spends your points: with no medicine in the bag it waits for you."),
          t("All four needs at 0 for an hour: a **run-away** button appears."),
        ],
      },
      { k: "h", t: t("Sleep protects it") },
      { k: "p", t: t("While it sleeps, energy comes back, the other needs drop about four times slower and they stop at a floor: food 30, joy 35, hygiene 45. Asleep it makes no care mistakes and doesn't get sick. So whenever you leave, let it sleep.") },
      {
        k: "table",
        head: [t("Situation"), t("What happens")],
        rows: [
          [t("Night, light still on"), t("It falls asleep by itself at 23:00 and wakes at 07:00")],
          [t("You press PWR"), t("Screen off, pet asleep. Only PWR wakes it")],
          [t("On battery, untouched for 5 minutes"), t("The same as pressing PWR, by itself")],
          [t("Plugged in, untouched for 90 seconds"), t("The standby clock: time, date and weather")],
          [t("Plugged in, untouched for 10 minutes"), t("Self-care: any need below 40 goes back to 50, one a minute, silently (no animation, no sound), and it can't get sick. This doesn't count as your care")],
        ],
      },
      { k: "h", t: t("Natures") },
      { k: "p", t: t("Each pet hatches with a nature: easygoing, glutton, playful, tidy or lazy. One need drops a little faster, and its favourite care gives more (a glutton gets +30 from a berry, a playful one +30 from play, a tidy one enjoys its bath). A mint from the shop gives it a new random nature.") },
      { k: "tip", t: t("A simple routine: berry, bath and play in the morning and after school, and PWR (or the light) when you leave. Candy is tasty but fattening, and being overweight makes it sick.") },
      {
        k: "shots",
        items: [
          { name: "care_feed", cap: t("The feed menu") },
          { name: "care_bath", cap: t("Bath time") },
          { name: "care_pat", cap: t("Petting") },
          { name: "sleep", cap: t("Asleep at night") },
        ],
      },
    ],
  },
  {
    id: "points",
    title: t("Earning points"),
    lead: t("Points buy items, eggs and fun. They come from real life: mostly chess, a little from walking."),
    blocks: [
      { k: "h", t: t("Chess") },
      { k: "p", t: t("Once a chess.com username is saved on the Wi-Fi page, the board reads that account's public games once a day at midnight (or at the next start if it was off). **Sync now** in settings does it right away.") },
      {
        k: "table",
        head: [t("What you did"), t("Points")],
        rows: [
          [t("Lost a game (10 minutes or more on the clock, or a daily game)"), t("5")],
          [t("Drew a game"), t("7")],
          [t("Won a game"), t("10")],
          [t("A new best rapid or daily rating"), t("20")],
          [t("Each new hundred in rapid (1000, 1100...)"), t("50")],
          [t("A new best in tactics or Puzzle Rush"), t("10")],
        ],
      },
      { k: "warn", t: t("Bullet, blitz and games against bots don't count. The first sync (and the first after changing the username) only records where you stand: no points for old games.") },
      { k: "h", t: t("Other ways") },
      {
        k: "list",
        items: [
          t("**Steps**: 1 point per 1,000 steps, up to 5 a day, and 10 more the day you reach 10,000. The board counts them itself, also with the screen off."),
          t("**Hockey practice** (from an iPhone shortcut): 1 point every 5 minutes, up to 6 a day."),
          t("**Rewards from home** (from a parent's iPhone shortcut): 0 to 100 points at a time for anything the parent likes, with no daily limit."),
          t("**Completing a region's Pokédex**: 200 points, a crown and a shiny legendary egg of that region."),
          t("**The farm** gives a small harvest every day after 07:00."),
        ],
      },
      { k: "h", t: t("The points book") },
      { k: "p", t: t("The last page of the shop (or tap the points at the top of the shop) shows this week day by day: earned in green, spent in orange, where it came from and where it went, plus last week. Every Monday the main screen shows a short summary.") },
      {
        k: "shots",
        items: [
          { name: "points_book", cap: t("The points book") },
          { name: "stats", cap: t("The stats page") },
        ],
      },
    ],
  },
  {
    id: "shop",
    title: t("Shop and bag"),
    lead: t("Tap the points at the top of the main screen."),
    blocks: [
      { k: "p", t: t("Swipe left to move through the pages: shop, bag, harvest (what you got from Fun), accessories and the points book. Buying always asks first (YES / NO).") },
      {
        k: "table",
        head: [t("Item"), t("Points"), t("What it's for")],
        rows: [
          [t("Candy"), t("2"), t("Food +10 and joy +12, but fattening")],
          [t("Medicine"), t("3"), t("Cures a sick pet")],
          [t("Strength potion"), t("5"), t("Raises strength: energy drops more slowly")],
          [t("Speed potion"), t("5"), t("Raises speed: joy drops more slowly")],
          [t("Common / rare / legendary egg"), t("10 / 30 / 100"), t("Your next companion")],
          [t("Shiny charm"), t("50"), t("Makes the next egg four times as likely to be shiny")],
          [t("Evolution potion"), t("100"), t("Skips the wait in days (needs still 40+)")],
          [t("Mega Stone"), t("150"), t("Mega Evolution for 24 hours, including on the farm and on your gym team")],
          [t("Mint"), t("50"), t("Gives your companion a new random nature")],
          [t("Shiny Candy"), t("500"), t("Makes your companion shiny right away (not the few species without shiny colours)")],
          [t("Accessories"), t("15-80"), t("Bow, flower, cap, witch hat, top hat, crown")],
        ],
      },
      { k: "tip", t: t("One win at chess is 10 points: five candies, or three medicines and a candy. A Mega Stone is also the prize for the first tournament gold of the day, so you rarely need to buy one.") },
      { k: "warn", t: t("An egg can only be opened when you have **no companion**. Send the current one to the farm first (long press it).") },
      {
        k: "shots",
        items: [
          { name: "shop", cap: t("The shop") },
          { name: "shop_confirm", cap: t("It asks first") },
          { name: "bag", cap: t("The bag") },
          { name: "accessories", cap: t("Accessories") },
        ],
      },
    ],
  },
  {
    id: "grow",
    title: t("Growing up"),
    lead: t("Levels, evolution, abilities, and what happens when a companion grows old."),
    blocks: [
      {
        k: "list",
        items: [
          t("**Level** follows evolution: in each stage it climbs to the level that species evolves at in the games (Bulbasaur 16, Ivysaur 32) right when it is due to evolve. In a final form, or while it waits to evolve, it gains a level every 4 hours, up to 100."),
          t("**Evolution** goes by age, the same for every Pokémon: the first at **3 days**, the second at **5 days**. All four needs must be at 40 or more, and each care mistake adds 2 hours."),
          t("When it is ready a button appears: evolve, or keep the form you like. An **evolution potion** skips the wait."),
          t("**Retiring**: 7 days after reaching its final form it asks to retire (you can stay together a while longer). It moves to the farm, the album keeps its page, and you open a new egg."),
        ],
      },
      { k: "h", t: t("Abilities") },
      { k: "p", t: t("Three abilities from 0 to 100 (there are no battles): **strength** slows energy loss by up to half, **speed** slows joy loss by up to half, and **endurance** cuts the chance of getting sick by up to 60%. Potions raise all three. The strength and speed potions are in the shop; the endurance potion is not sold: it turns up in the grass and on Fun treasure hunts. Endurance also grows by 1 for every 3 hours of good care (all needs at 40 or more; the screen being off counts in the daytime, night sleep and lights off pause it). Fruits from the orchard raise them as training, which also counts in the tournament and the gyms: strength where Attack counts, speed where Speed counts and endurance where HP and Defense count.") },
      { k: "h", t: t("Eggs and shinies") },
      {
        k: "table",
        tight: true,
        head: [t("Egg"), t("Rare species"), t("Legendary")],
        rows: [
          [t("Common"), t("10%"), t("3%")],
          [t("Rare"), t("20%"), t("6%")],
          [t("Legendary"), t("30%"), t("10%")],
        ],
      },
      { k: "p", t: t("These are the base chances; good care of the companion before it improves them. Eggs only bring species from regions you have opened, and never one that is already in your farm. About 1 egg in 48 is **shiny** (1 in 24 after a proper farewell); a shiny charm in the bag is used on the next egg and makes it four times as likely.") },
      { k: "h", t: t("Mega Evolution") },
      { k: "p", t: t(`Use a **Mega Stone** from the bag: ${MEGAS.length} species (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) Mega Evolve for 24 hours and then change back. They stay Mega on the farm and when you pick them from there for your gym team. It adds 15% in the tournament and the gyms. If your companion has no Mega form, the stone is greyed out in the bag and can't be tapped.`) },
      {
        k: "p",
        t: t(
          `The Pokémon that can Mega Evolve: ${megaNames()}. Only Mega forms with animated pixel sprites from the PMD SpriteCollab project are in the game, so some from the main games are missing for now, such as Mega Blastoise or Mega Charizard Y. More can be added when their sprites are drawn.`,
        ),
      },
      {
        k: "shots",
        items: [
          { name: "card", cap: t("Profile") },
          { name: "abilities", cap: t("Abilities") },
          { name: "medals", cap: t("Medals") },
        ],
      },
    ],
  },
  {
    id: "dex",
    title: t("Pokédex, farm and album"),
    lead: t("1,025 Pokémon in nine regions, and a home for everyone you have raised."),
    blocks: [
      { k: "h", t: t("Pokédex") },
      {
        k: "list",
        items: [
          t("Swipe right from the main screen: one cover per region. Swipe on for the next region, tap a cover for its grid (up and down for pages), tap a Pokémon for its page."),
          t("A species is registered when you raise it: by hatching it or by evolving into it."),
          t("The nine regions open **in order**: the next one opens once every common and rare species of the current one is registered. With **Easy regions** ticked on the Wi-Fi page, any 10 registered species are enough; turning it off later closes nothing."),
          t("Completing a region gives 200 points, a crown and a shiny legendary egg of that region."),
        ],
      },
      { k: "h", t: t("Farm") },
      {
        k: "list",
        items: [
          t("**Long press** your companion to send it to the farm. Swipe left for activities and tap **Farm** to visit."),
          t("The farm keeps one of each species: if one is already there, another of the same species can't go in (you can release it instead)."),
          t("Farm Pokémon keep growing at a tenth of the speed (without evolving), come back healthy, and sometimes walk across the main screen."),
          t("You can take one back at any time. You need **two** in the farm to enter the gyms, and different types open more of Fun."),
          t("Tap the heart on a farm Pokémon's page to make it a favourite: favourites come first when you pick Pokémon for the gyms and Fun."),
        ],
      },
      { k: "h", t: t("Album and backup") },
      { k: "p", t: t("The album button is at the bottom of the farm: one page for every companion that has left, with its dates, level, medals and how it ended. The whole game is backed up to the SD card once a day (Wi-Fi details are not included). In settings, **BACKUP** saves a fresh copy at any moment or restores it; both ask first.") },
      {
        k: "shots",
        items: [
          { name: "dex_cover", cap: t("A region's cover") },
          { name: "dex_grid", cap: t("The grid") },
          { name: "dex_detail", cap: t("A Pokémon's page") },
          { name: "farm", cap: t("The farm") },
          { name: "album", cap: t("The album") },
        ],
      },
    ],
  },
  {
    id: "tournament",
    title: t("Tournament"),
    lead: t("Eleven sports events. Nobody fights and nobody taps: you choose the event and watch."),
    blocks: [
      { k: "p", t: t("Swipe left, tap **Tournament** and pick an event. Your companion competes against two Pokémon drawn at random. The result depends on its species' stats (each event weighs them its own way), its training, its evolution stage, Mega Evolution (+15%), its type and a little luck, so the strongest doesn't always win.") },
      {
        k: "table",
        head: [t("Event"), t("What counts"), t("Type bonus")],
        rows: [
          [t("100m dash"), t("Speed"), t("Electric +15%, Fighting +10% (Rock, Steel -10%)")],
          [t("Hurdles"), t("Speed and spring"), t("Fighting +15%, Bug +10% (Rock, Steel -10%)")],
          [t("50m swim"), t("Speed and stamina"), t("Water +25%, Ice +10% (Fire, Rock -15%)")],
          [t("Long jump"), t("Power and speed"), t("Fighting, Flying +15% (Rock, Steel -10%)")],
          [t("High jump"), t("Power"), t("Flying +25%, Psychic +15% (Rock, Steel -15%)")],
          [t("Weights"), t("Power and steadiness"), t("Fighting +20%, Steel, Rock +15% (Flying, Fairy, Bug -10%)")],
          [t("Climbing"), t("Power and speed"), t("Rock +20%, Ground +15%, Bug +10% (Water, Steel -10%)")],
          [t("Diving"), t("Technique"), t("Water +20%, Psychic, Flying, Fairy +10% (Fire, Rock -15%)")],
          [t("Skating"), t("Speed"), t("Ice +25%, Fairy +10% (Fire -15%)")],
          [t("Torch run"), t("Stamina"), t("Fire +25%, Dragon +10% (Water, Ice -10%)")],
          [t("Trail run"), t("A bit of everything"), t("Dark, Ghost +15%, Poison, Grass +10% (Steel, Rock -10%)")],
        ],
      },
      { k: "tip", t: t("Pick the event that suits its type: a Water type in the pool, a Fire type in the torch run. The first **gold** of the day gives a **Mega Stone**.") },
      { k: "p", t: t("Competing tires it a little. It can't take part while asleep, sick or very tired.") },
      {
        k: "shots",
        items: [
          { name: "tournament_menu", cap: t("Choosing an event") },
          { name: "tournament_race", cap: t("The race") },
          { name: "tournament_podium", cap: t("The podium") },
        ],
      },
    ],
  },
  {
    id: "gyms",
    title: t("Gyms and the League"),
    lead: t("72 gyms with the leaders and badges from the games. Still sport: a three-against-three team contest."),
    blocks: [
      {
        k: "steps",
        items: [
          t("Swipe left and tap **Gyms**. The list is also your badge case; swipe left and right to change region."),
          t("Your team is your companion plus **two Pokémon from the farm**. Each gym picks the three events that suit its type best."),
          t("Before starting you can swap who does which event. The leader puts each of theirs where it does best."),
          t("Each event is one against one. **Win two of the three** and the badge is yours."),
        ],
      },
      {
        k: "list",
        items: [
          t("Gyms open with their region and go in order: you need the badge of the one before. **One try per gym per day.**"),
          t("Each gym is harder than the last: the leaders' Pokémon get better genes and more training."),
          t("Badges 2, 4 and 6 of a region also give a rare egg; badge 8 gives a legendary egg."),
          t("With all 8 badges the region's **League** opens: the Elite Four and then the Champion, one after the other (one try a day). The first win gives a legendary egg and a shiny charm."),
        ],
      },
      { k: "tip", t: t("Teammates use their own training, so feed orchard fruits to the farm Pokémon you take to the gyms.") },
      {
        k: "shots",
        items: [
          { name: "gyms_list", cap: t("Gyms and badges") },
          { name: "gyms_lineup", cap: t("Choosing the line-up") },
          { name: "gyms_detail", cap: t("A gym") },
        ],
      },
    ],
  },
  {
    id: "fun",
    title: t("Fun"),
    lead: t("Four little activities, one for every type. They cost points and never give any."),
    blocks: [
      { k: "p", t: t("Swipe left and tap **Fun**. Your companion goes if it is the right type (and awake, healthy and not too tired); otherwise you pick one of the right type from the farm. That is why collecting different types pays off.") },
      {
        k: "table",
        head: [t("Activity"), t("Types"), t("Cost"), t("How"), t("What you get")],
        rows: [
          [t("Orchard"), t("Grass, Bug, Ground, Poison, Fairy"), t("8 per plot"), t("3 plots in real time: plant, water once (ripe in 12 h, or 24 h without water), harvest"), t("2-3 fruits")],
          [t("Fishing"), t("Water, Ice, Dragon"), t("5"), t("Cast, then tap when the float dips"), t("Fish, pearls, now and then a water-type egg")],
          [t("Mining"), t("Rock, Steel, Fighting, Fire"), t("10"), t("Tap the rock until it breaks"), t("Mega Stone shards (10 make a stone), sometimes a fossil egg")],
          [t("Treasure"), t("Normal, Flying, Electric, Psychic, Ghost, Dark"), t("8"), t("It sets off for an hour, then you collect"), t("Candy, medicine, potions, an accessory, rarely a shiny charm")],
        ],
      },
      { k: "tip", t: t("Chess brings luck the same day: if you **played**, one more thing from every activity; if you **won**, rare finds are twice as likely.") },
      {
        k: "list",
        items: [
          t("**Fruits** raise training: strength, endurance and speed fruit +3 each; the gold fruit +3 to all three and full joy. Up to 3 a day per Pokémon count (after that they are just a snack)."),
          t("Farm Pokémon can eat fruits too: open one in the farm and tap a fruit at the top of its page."),
          t("**Fish** fills it up and a **pearl** makes it very happy. Both, and the fruits, appear as a second row in the Feed menu."),
          t("While your companion is out on a treasure hunt, the main screen shows a sign with the minutes left."),
        ],
      },
      {
        k: "shots",
        items: [
          { name: "fun_list", cap: t("The four activities") },
          { name: "fun_orchard", cap: t("The orchard") },
          { name: "fun_fishing", cap: t("Fishing") },
        ],
      },
    ],
  },
  {
    id: "friends",
    title: t("Friends: meet and mail"),
    lead: t("When a friend has a board too. Meeting and mail never give points."),
    blocks: [
      { k: "h", t: t("Becoming friends") },
      {
        k: "steps",
        items: [
          t("Put the two boards side by side. On both, swipe left, tap **Friends** and then **Meet**."),
          t("Each board finds the other. Tap the other board and say yes on both."),
          t("Both screens show the same **4-digit code**. If it matches, you are friends."),
        ],
      },
      { k: "p", t: t("While the Meet page is open the boards talk to each other directly by radio and home Wi-Fi pauses; it comes back when you close the page or after 3 idle minutes.") },
      { k: "h", t: t("With a friend nearby") },
      {
        k: "list",
        items: [
          t("**Play**: the two Pokémon run, catch and dance together. Tap your own Pokémon at the same moment and they high-five."),
          t("**Gift**: pick something from the bag. It only goes if your friend accepts; otherwise it comes back."),
          t("**Trade**: each of you picks one Pokémon from your farm, you both see the pair, and when both say yes they swap. Only farm Pokémon (never your companion), two different species, and not one your friend's farm already has. Nothing is ever lost: if something goes wrong, at worst you both keep a copy."),
          t("**Race and gyms together**: a tournament race with a third random rival; at a gym the one who invites brings two and the friend's companion is the third."),
          t("**Photo**: one per friend per day, the first time you meet, kept on the SD card. The Pokédex also marks the species a friend has raised."),
        ],
      },
      { k: "h", t: t("Mail, when you are apart") },
      {
        k: "list",
        items: [
          t("**Visit**: your companion goes to their screen, says hello and stays a few minutes."),
          t("**Postcard**: a messenger (your companion or a farm Pokémon) carries one of 12 phrases and one of 8 pictures."),
          t("**Gift**: an item from the bag, taken out when it is sent."),
        ],
      },
      { k: "p", t: t("Mail arrives at the next sync: every 15 minutes when plugged in, with the weather on battery, or right away with **Sync now** on the friend's page. The messenger walks onto your friend's main screen and waits with an envelope or a gift box until it is tapped. A gift that never arrives comes back after 14 days. Everything is encrypted with the key the two boards made when they paired.") },
      {
        k: "shots",
        items: [
          { name: "friends", cap: t("Friends") },
          { name: "friends_meet", cap: t("Meeting") },
          { name: "friends_play", cap: t("Playing together") },
          { name: "friends_mail", cap: t("Mail") },
        ],
      },
    ],
  },
  {
    id: "world",
    title: t("More to discover"),
    lead: t("Surprises in the grass, real weather, holidays, and points from a phone."),
    blocks: [
      { k: "h", t: t("Surprises in the grass") },
      { k: "p", t: t("Now and then a tuft of grass rustles on the main screen. Tap it. There is one a day (two candies, a medicine, a potion or a common egg), one a week from Monday (a rare egg, a shiny charm or two potions, endurance plus strength or speed; blue sparkles) and one a month (a legendary egg, a Mega Stone or an evolution potion; gold sparkles). They never give points.") },
      { k: "h", t: t("Weather, seasons and holidays") },
      {
        k: "list",
        items: [
          t("With Wi-Fi the board shows the real weather where you live: rain, snow, fog and storms, with sunrise and sunset. Weather changes moods by type: Water types enjoy rain, Ice types enjoy snow, Grass types enjoy sun."),
          t("The scenery follows the seasons and thirteen holidays, from New Year and Lunar New Year to Halloween and Christmas, and there is a birthday too."),
          t("**Standby clock**: plugged in and untouched for 90 seconds, the screen becomes a large clock with the date and the weather. Tap to go back."),
        ],
      },
      { k: "h", t: t("Steps from an iPhone") },
      { k: "p", t: t("Handy when the board stays at home. The board must be on the home Wi-Fi and plugged in, or awake on battery (screen on: press PWR first; it goes offline when the screen turns itself off), the phone on the same network. Your code is on the stats page (settings, then stats).") },
      {
        k: "steps",
        items: [
          t("In the Shortcuts app: Automation, New Automation, **Time of Day** (for example 9:00 PM, daily), Run Immediately."),
          t("Add **Find Health Samples**: Type is Steps, Start Date is Today."),
          t("Add **Calculate Statistics**: Sum of the Health Samples."),
          t("Add **Get Contents of URL**: http://tamapoke.local/steps?n= + the Sum + &k= + your code."),
        ],
      },
      { k: "p", t: t("The first time, allow local network access. The board keeps the higher of the phone's count and its own, so nothing is counted twice.") },
      { k: "h", t: t("Hockey practice from an iPhone") },
      {
        k: "steps",
        items: [
          t("A new shortcut with **Ask for Input**: type Number, prompt “Minutes of hockey practice?”."),
          t("Add **Get Contents of URL**: http://tamapoke.local/hockey?min= + Provided Input + &k= + your code (the same one as for steps)."),
        ],
      },
      { k: "p", t: t("1 point every 5 minutes, up to 6 a day. Keep the shortcut on a parent's phone so the points stay honest.") },
      { k: "h", t: t("Rewards from a parent's iPhone") },
      {
        k: "steps",
        items: [
          t("A new shortcut with **Ask for Input**: type Number, prompt “How many points? (1-10)”."),
          t("Add **Get Contents of URL**: http://tamapoke.local/reward?pts= + Provided Input + &k= + your code (the same one as for steps)."),
        ],
      },
      { k: "p", t: t("0 to 100 points at a time, for chores, reading or a good day, with no daily limit. The board wakes up and shows the reward; the points book has a line for it. Same conditions: board plugged in or awake, phone on the same Wi-Fi.") },
      { k: "h", t: t("Voice control") },
      { k: "p", t: t("With a Stack-chan or another xiaozhi voice assistant, the board can be asked how the pet is and told to feed it, play, bathe it or put it to bed. The setup is in the README.") },
      {
        k: "links",
        items: [{ t: t("Read the README on GitHub"), href: "https://github.com/Mu-Muu/TamaPoke#readme" }],
      },
      {
        k: "shots",
        items: [
          { name: "grass", cap: t("Something in the grass") },
          { name: "scene_snow_night", cap: t("A snowy night") },
          { name: "scene_christmas", cap: t("Christmas") },
          { name: "standby", cap: t("The standby clock") },
        ],
      },
    ],
  },
  {
    id: "faq",
    title: t("If something looks wrong"),
    lead: t("The questions that come up most."),
    blocks: [
      {
        k: "qa",
        items: [
          {
            q: t("The screen is black and touching it does nothing."),
            a: t("Press **PWR**. The screen was turned off with the button, or by itself after 5 minutes on battery, and then only the button turns it back on. If nothing happens, the battery may be empty or the board switched off: plug it in."),
          },
          {
            q: t("I played chess and got no points."),
            a: t("Check four things: the game had 10 minutes or more on the clock (bullet, blitz and bots don't count); the username on the Wi-Fi page is right; the board has synced since (at midnight, at the next start, or with Sync now); and it wasn't the very first sync, which only records where you stand."),
          },
          {
            q: t("It won't connect to Wi-Fi."),
            a: t("The board only uses 2.4 GHz networks. On an iPhone hotspot turn on Maximize Compatibility. Public Wi-Fi that asks you to accept on a web page won't work: use a phone hotspot. To change a network, open the Wi-Fi page again and fill in only the field you want to change."),
          },
          {
            q: t("I bought an egg but can't open it."),
            a: t("An egg opens only when you have no companion. Long press your current one and send it to the farm; you can take it back later."),
          },
          {
            q: t("The gyms won't let me in."),
            a: t("You need two Pokémon in the farm for the team, and the badge of the gym before. Each gym allows one try a day."),
          },
          {
            q: t("It is sick."),
            a: t("Feed, then Medicine (3 points in the shop). If there is one in the bag, it takes it by itself after 10 minutes awake. Clean up poops and go easy on candy to keep it healthy."),
          },
          {
            q: t("The evolution button doesn't appear."),
            a: t("All four needs must be at 40 or more, and each care mistake adds 2 hours to the wait. An evolution potion (100 points) skips the wait in days, but the four needs still have to be at 40 or more."),
          },
          {
            q: t("I got a new board. Can I move my game to it?"),
            a: t(
              "Yes. On the old board open settings, tap **BACKUP** and **SAVE NOW**. Put its SD card in the new board (the card also holds the farm, the album and the friend photos). Flash the new board, pick any starter, set up Wi-Fi so the clock is right, then tap BACKUP and **RESTORE**. Wi-Fi details are the only thing that does not move. When the new board looks right, erase the old one with the web installer so two boards don't share one game.",
            ),
          },
          {
            q: t("Will an update erase my game?"),
            a: t("No. The web installer only replaces the program, as long as you leave **Erase device** unticked: ticking it wipes the game. The backup on the SD card is a second copy: tap **BACKUP** and **SAVE NOW** in settings before updating if you want it fresh, and **RESTORE** brings it back."),
          },
        ],
      },
    ],
  },
];
