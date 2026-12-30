
#include <mud/secure.h>
#include <areas/common.h>
#include <living/consents.h>
#include <living/death.h>
#include <basic/communicate.h>
#include <room/location.h>
#include <mud/translations.h>
#include <files/postal.h>
#include <translations/races.h>
#include <translations/inform.h>
#include <language.h>

// prototypes
nomask void start_player(varargs int reconnected);
nomask void check_mandatory_inventory();
nomask void move_to_last_pos();

nomask void start(varargs int going_invis, int is_new_player, int reconnected, object destination)
{
  object tmp;
  mapping mail_stat;
  int aged_mail;

  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  if (!reconnected)
  {
    if (query_property(GUEST_PROP))
      log_file("enter", sprintf("Enter : %-15s %s (guest) [%s]\n",
                          name, ctime(time(), 4),
                          query_ip_number(this_user())+" ("+query_ip_name(this_user())+")"));
    else
      log_file("enter", sprintf("Enter : %-15s %s [%s]\n",
                          name, ctime(time(), 4),
                          query_ip_number(this_user())+" ("+query_ip_name(this_user())+")"));
  }

  set_short(capitalize(name));

  if (time_on < -5000*24*60*60)
    time_on += time();
  if (time_on > 0)
    time_on = 0;
  time_on += time();

  // show welcome message for the specific game
  if (last_pos && strlen(last_pos))
  {
    string game, welcome, lang;
    object master;

    lang = GLOBAL_COMPILE_LANG;
    game = game_from_path(last_pos);
    // a bilingual game keeps one welcome per language, a game in one
    // language keeps it in its docs directory
    welcome = "/games/" + game + "/docs/" + lang + "/welcome.txt";
    if (!file_exists(welcome))
      welcome = "/games/" + game + "/docs/welcome.txt";
    master = load_object("/games/" + game + "/master.c");

    // the welcome is a drawing of the game's name, framed and centred, with
    // a blank line on each side; without one, a line names the game. Test
    // characters, driven by tools, skip it.
    if (!name || strlen(name) < 4 || name[0..3] != "test")
    {
      if (file_exists(welcome))
        write("\n" + handler("frames")->centred_frame(read_file(welcome),
                _LANG_START_WELCOME_TITLE, "default", 1) + "\n");
      else if (master)
        write(_LANG_START_CONNECTING_GAME);
    }
  }
  
  start_player(reconnected);

  // Move messages resolve to the current server's language defaults when a
  // slot is empty (see movement.c), and races re-apply their own phrasing in
  // start_player above, so no reseeding is needed here.

  CHAT_HANDLER->init_player_channels(query_property(CHANNELS_PROPERTY), this_object());
  // channel_init();

  // death stuff
  if (query_dead())
  {
    tmp = clone_object(DEATH_SHADOW);
    if (tmp)
      tmp->setup_shadow(this_object());
  }

  if (query_old_property(NORAISE_PROP))
  //    DEATH_CHAR->person_died(query_name());
    set_dead(1);

  // move the player to its initial destination
  if (reconnected && destination)
  {
    move_living("X", destination);
  }
  else
  {
    move_to_last_pos();

    if (query_coder())
      event(users(), "inform", _LANG_START_INFORM_CODER, 
            INFORM_EVENT_LOGON_CODERS, this_object()->user());
    else
      event(users(), "inform", _LANG_START_INFORM_PLAYER, 
            INFORM_EVENT_LOGON, this_object()->user());

    if (user()->query_invis() < 2)
      event(environment(this_object()), "login", this_object());

    if (query_property(PASSED_OUT_PROP))
      call_out("remove_property", 20, PASSED_OUT_PROP);

    // the mounts we own that were out are made again where they stood
    catch(handler("riding", this_object())->owner_enter(this_object()));
  }

  // check items we have lost from our inventory
  call_out("check_mandatory_inventory", 1);

  // letters past their age go away, and the rest are announced
  if (!query_property(GUEST_PROP))
  {
    aged_mail = POSTAL_D->age_mail(query_name());
    if (aged_mail)
      write(_LANG_START_MAIL_AGED);

    mail_stat = POSTAL_D->mail_status(query_name());
    if (mail_stat["unread"])
      write(_LANG_START_MAIL_UNREAD);
  }

  // removed these things about executing scripts on login, neverbot 4/2003
  // exec_alias("login","");

  last_log_on = time();
  ontime = time();

  // ident stuff.  -- Hamlet
  // if (!catch(load_object("/net/identd")))
  //  IDENTD->do_ident(this_object(), this_object());
} /* start() */

// The place a path names, a location (.o) or a room, or nil when it is gone.
private object _load_place(string path)
{
  object place;

  if (!path || !strlen(path))
    return nil;

  if (strlen(path) > 2 && path[strlen(path) - 2 ..] == ".o")
    return load_object(LOCATION_HANDLER)->load_location(path);

  place = nil;
  catch(place = load_object(path));
  return place;
}

// Where a player goes when the place they last stood in is gone: the start of
// the game that place belonged to, or the mud's own start when it belonged to
// none, or that game's start does not load either.
private object _start_of_last_game()
{
  object master, place;
  string game;

  game = game_from_path(last_pos);
  master = nil;
  if (game && strlen(game))
    catch(master = load_object("/games/" + game + "/master.c"));

  place = master ? _load_place(master->query_start_location()) : nil;
  return place ? place : load_object(START_POS);
}

nomask void move_to_last_pos()
{
  object last;

  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  if (!strlen(last_pos))
  {
    // TODO: MULTIEXITS_ROOM does not exist 
    // if (query_level() >= 5)
    // {
    //   last_pos = MULTIEXITS_ROOM;
    //   move_living("X", last_pos);
    // }
    // else
    // {
      move_living("X", START_POS);
    // }
  }
  else
  {
    // a location (.o) or a room; one that is gone sends the player to the start
    // of the game it belonged to
    last = _load_place(last_pos);
    move_living("X", last ? last : _start_of_last_game());
  }
}

// The items every player of this game must carry (they can be lost by some
// error in saving or loading the character): the game's master says which,
// MUST_HAVE when it does not. A recall item replacing another one -- the game
// changed which one it hands out -- keeps the place it had marked.
nomask void check_mandatory_inventory()
{
  int i, j, found;
  string * items;
  object * obs;
  object ob, master;

  // if we are creating the character, his level is zero, we must not do this
  if (query_level() < 1)
    return;

  master = game_master_object(this_object());
  items = master ? (string *)master->query_mandatory_items() : nil;
  if (!items)
    items = MUST_HAVE;

  obs = all_inventory(this_object());

  for (i = 0; i < sizeof(items); i++)
  {
    found = 0;
    for (j = 0; j < sizeof(obs); j++)
      if (base_name(obs[j]) == items[i])
        found = 1;

    if (found)
      continue;

    ob = clone_object(items[i]);
    if (!ob)
      continue;

    if (ob->query_recall())
      for (j = 0; j < sizeof(obs); j++)
        if (obs[j] && obs[j]->query_recall())
        {
          ob->set_destination(obs[j]->query_destination_path(),
                              obs[j]->query_destination_name());
          obs[j]->dest_me();
        }

    ob->move(this_object());
    this_object()->user()->add_notification("inventory", _LANG_NEW_MANDATORY_ITEM);
  }
}

nomask void start_player(varargs int reconnected)
{
  int lockout;

  reset_get();

  // player migrations
  if (this_object()->update_player())
    tell_player(this_object(), "Tu ficha ha sido actualizada.\n");

  living::start_player();

  reset_all();

  // On a linkdead reconnect the body is intact and already holds its
  // inventory and its purse; reloading the auto_load or the saved
  // money_array would add every item and every coin a second time
  // (doubling on each reconnect). Only load them on a fresh entry. The purse
  // goes in first: a holder is refused what does not fit, and the coins must
  // not be what is left out.
  if (!reconnected)
  {
    start_money();
    call_out("do_load_auto", 0);
    add_timed_property(LOADING_PROP, 1, 50);
  }

  // Helpless (relatively) for a while after you log in, you can run...
  // but you can't hide.
  // Added to make it very undesirable to log out
  if (query_property(PACIFY_PROP))
    lockout = LOGINLOCK * 10;
  else
    lockout = LOGINLOCK;

  // old NOCAST and NOGUILD
  add_timed_property(NOSKILL_PROP, 1, lockout);

  // a sentence that ran out while away is ended, one still running is served
  catch(handler("crimes", this_object())->watch_login(this_object()));

  /* Vamos a olvidarnos de estas cosas por ahora, neverbot 4/2003
  // birthday_gifts(); // check if birthday today and give gifts
  */

  // TODO wimpy
  // if (wimpy > 100)
  //     wimpy = 25;

} /* start_player() */

int do_load_auto()
{
  object ranking;

  load_auto_load(auto_load, this_object());

  reset_hands();

  remove_timed_property(LOADING_PROP);
  call_out("do_auto_equip",3);

  // Añadimos jugadores al ranking segun reconectan, neverbot 06/10
  // (solo los que no son invitados)
  if (!query_property(GUEST_PROP))
  {
    ranking = load_object(RANKING_OB);

    if (ranking)
      ranking->update(this_object());
  }
}

int query_auto_equip() { return auto_equip; }
void set_auto_equip(int value) { auto_equip = value ? 1 : 0; }

void do_auto_equip()
{
  if (auto_equip)
    this_object()->do_equip("");
}

