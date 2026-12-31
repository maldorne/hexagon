
#include <user/user.h>
#include <user/input.h>
#include <mud/secure.h>
#include <user/login.h>
#include <user/player.h>
#include <translations/pov.h>
#include <language.h>

inherit obj           "/lib/core/object";
inherit security      "/lib/user/security";
inherit communicate   "/lib/user/communicate";
inherit inform        "/lib/user/inform";
inherit help          "/lib/user/help";
inherit prompt        "/lib/user/prompt";
inherit role          "/lib/user/role";
inherit more_string   "/lib/user/more_string";
inherit account       "/lib/user/account";
inherit notifications "/lib/user/notifications";
inherit ui            "/lib/user/ui";
inherit editor        "/lib/user/editor";
inherit demos         "/lib/user/demos";

// interactive object info
static object redirect_input_ob;       // object that will catch input and
static string redirect_input_function; // function inside that object
static mixed  redirect_input_args;     // optional arguments passed to the function

static int timestamp;       // last input time
static int echo;            // input echo

int start_time;             // time of first connection
int last_connected;
string last_on_from;        // last ip the user connected from

static object _player;      // player avatar
static string _player_name; // player name

// Snooping: who is reading this session over our shoulder, and whose session
// we are reading. Static on purpose -- watching somebody must not survive a
// reboot, or a link nobody remembers making would come back after one.
static object _snooped_by;
static object _snooping;

// user account info
string account_name;        // user email

string real_name;
string birthday;
string location;
string * player_list;

int brief;                  // brief/verbose mode
int pov;                    // point of view

static int save_counter;    // each reset counter
static int last_command;    // time of last command

// idle grace period, in MINUTES, tunable per-user via the `idle` command.
// Same value drives two situations:
//   1. AFK auto-kick: if the interactive player sends no input for this
//      many minutes, cron_step -> idle_out() force-quits the session.
//   2. Linkdead grace: if the TCP connection drops, the user object is
//      kept alive for this many minutes so a reconnect can take over
//      the same player object with all its runtime state. Once the
//      grace expires, the player is destructed for good.
#define IDLE_GRACE_DEFAULT 10
#define IDLE_GRACE_MIN     5
#define IDLE_GRACE_MAX     15
static int linkdead;
static int linkdead_at;
static int linkdead_handle;
int idle_grace;   /* persisted, tunable via `idle` — set in create() */

// forward declarations for functions defined later in this file but
// called from close() / idle_out() above them.
nomask void save_me();
void dest_me();
static void dest_player();
static void save_player();
nomask int query_idle();

#include "/lib/user/start.c"

void create()
{
  notifications::create();
  account::create();
  ui::create();
  editor::create();
  demos::create();
  communicate::create();
  inform::create();
  more_string::create();
  help::create();
  prompt::create();
  security::create();
  role::create();
  obj::create();

  _player = nil;
  _player_name = "";
  if (!idle_grace)
    idle_grace = IDLE_GRACE_DEFAULT;

  player_list = ({ });
  account_name = "";
  real_name = "";
  birthday = "";
  location = "";

  seteuid(PLAYER_EUID);

  timestamp      = 0;
  echo           = 1;
  brief          = 0; // by default, verbose mode on
  pov            = 0; // index in the array POV_TYPES

  start_time     = time();
  last_connected = time();
  last_on_from   = "";

  save_counter   = 0;
  last_command   = time();

  redirect_input_ob       = nil;
  redirect_input_function = "";
  redirect_input_args     = ({ });

  if (clonep(this_object()))
    set_heart_beat(1);

  notifications_commands();
  event_commands();
  editor_commands();
  account_commands();
  security_commands();
  ui_commands();
}

// void init()
// {
//   // main inherit last
//   obj::init();
// }

// do not allow movement of the user object
int move(mixed dest, varargs mixed messin, mixed messout)
{
  return obj::move(LOGIN_LOUNGE, messin, messout);
}

nomask int query_link() { return 0; }
nomask int query_player() { return 0; }
nomask int query_user() { return 1; }
nomask object user() { return this_object(); }
// total time connected
nomask int query_timestamp() { return timestamp; }
void set_verbose(int v) { brief = !v; }
int query_verbose() { return !brief; }

void dest_me()
{
  // leave the screen of the client as it was found
  ui_reset();

  // a link is only as alive as its two ends
  if (_snooping)
    catch(_snooping->set_snooped_by(nil));
  if (_snooped_by)
    catch(_snooped_by->set_snooping(nil));

  dest_player();

  // remove the user from the user handler
  if (clonep(this_object()))
    find_object(USER_HANDLER)->remove_user(this_object());

  role::dest_me();
  obj::dest_me();
}

/**
 * Take the body with the user. A user never leaves its body in the world:
 * one whose own dest_me fails is destructed outright.
 */
static void dest_player()
{
  if (_player && catch(_player->dest_me()) && _player)
    destruct(_player);
}

/**
 * Save the body this user plays. A clone still waiting at the login prompt,
 * beside the body of the same name in the world, is not saved over its file.
 */
static void save_player()
{
  if (_player && find_player(_player->query_name()) == _player)
    catch(_player->save_me());
}

nomask object player() { return _player; }

nomask object query_snooped_by() { return _snooped_by; }
nomask object query_snooping() { return _snooping; }

// Start or stop watching `target`. Answers 0 when the secure object refuses.
// Only it decides who may watch whom; this only keeps the two ends in step, so
// neither is left pointing at a link the other has dropped.
nomask int set_snooping(object target)
{
  if (!SECURE->valid_snoop(this_object(), target))
    return FALSE;

  if (_snooping)
    _snooping->set_snooped_by(nil);

  _snooping = target;

  if (target)
    target->set_snooped_by(this_object());

  return TRUE;
}

// The other end of the link, set by the user object that watches us. A watcher
// is only accepted while it says it is watching us, so the link cannot be
// claimed from outside the pair.
nomask void set_snooped_by(object watcher)
{
  if (watcher && watcher->query_snooping() != this_object())
    return;

  _snooped_by = watcher;
}
nomask int set_player_ob(object ob)
{
  object old_player;

  // do we have an old player object?
  // this happens on login when we change from a link object to 
  // a player object
  old_player = _player;

  // for safety reasons, we allow set_player_ob only to be called from /lib/core/login
  if (!SECURE->valid_progname("/lib/core/login"))
    return 0;

  _player = ob;
  _player->set_user_ob(this_object());
  _player_name = _player->query_name();

  if (objectp(old_player) && (old_player != _player))
    catch(old_player->dest_me());

  return 1;
}

// called from the input_to efun
nomask int set_input_to(object obj, string func, varargs int flag, mixed args...)
{
  if (redirect_input_ob == nil)
  {
    redirect_input_ob = obj;
    redirect_input_function = func;
    redirect_input_args = args;

    if (flag)
    {
      echo = 0;
      ::send_message(0);
    }

    return TRUE;
  }

  return FALSE;
}

nomask int query_input_to()
{
  return (redirect_input_ob != nil);
}

// called from the driver
static void open()
{
  mixed * old_context;

  timestamp = time();

  stderr(" ~~~ user::open()\n");

  // preserve current context
  old_context = MUDOS->query_execution_context();;

  MUDOS->set_current_verb("");
  MUDOS->set_current_command("");
  MUDOS->set_notify_fail_msg("");
  MUDOS->set_initiator_user(this_object());
  MUDOS->set_initiator_object(this_object()->player() ? this_object()->player() : this_object());

  LOGIN->logon(this_object());

  // restore the context when the connection happened
  MUDOS->restore_execution_context(old_context);

  stderr(" ~~~ end user::open()\n");
}

// called from the driver
static void close(int flag)
{
  catch_tell(_LANG_DISCONNECTED);

  // flag == 1 means DGD is already destructing this object. Through our own
  // dest_me the body is gone by now; a user destructed directly takes its
  // body with it, saved first, as when the linkdead grace runs out.
  if (flag)
  {
    if (_player)
    {
      save_player();
      dest_player();
      if (clonep(this_object()))
        find_object(USER_HANDLER)->remove_user(this_object());
    }
    return;
  }

  // Pre-login sockets have no authenticated session to preserve. Drop
  // them immediately so their _users entry is cleaned up and does not
  // linger for the full grace window.
  if (!account_name || account_name == "")
  {
    dest_me();
    return;
  }

  // Natural TCP drop after a completed login: persist state, mark
  // linkdead and schedule cleanup. If the same account reconnects
  // within `idle_grace` minutes the login flow will call reattach_from()
  // on the new user, cancel the pending timeout, and destruct this
  // object silently.
  save_player();
  catch(save_me());

  linkdead = 1;
  linkdead_at = time();

  if (idle_grace < IDLE_GRACE_MIN)
    idle_grace = IDLE_GRACE_MIN;
  if (idle_grace > IDLE_GRACE_MAX)
    idle_grace = IDLE_GRACE_MAX;

  linkdead_handle = call_out("linkdead_timeout", idle_grace * 60);
}

// Player-facing setter for the idle grace period, in MINUTES
// (used by the `idle` command). Clamped to [IDLE_GRACE_MIN, IDLE_GRACE_MAX].
nomask int set_idle_grace(int minutes)
{
  if (minutes < IDLE_GRACE_MIN)
    minutes = IDLE_GRACE_MIN;
  if (minutes > IDLE_GRACE_MAX)
    minutes = IDLE_GRACE_MAX;
  idle_grace = minutes;
  return idle_grace;
}

nomask int query_idle_grace() { return idle_grace; }
nomask int query_idle_grace_min()   { return IDLE_GRACE_MIN; }
nomask int query_idle_grace_max()   { return IDLE_GRACE_MAX; }

// Periodic hook fired by the DGD heart_beat scheduler on this user
// object. Drives per-user periodic work that has to happen while the
// connection is alive.
void heart_beat()
{
  if (!interactive(this_object()))
    return;

  ui_heart_beat();

  // AFK auto-kick
  if (query_idle() >= idle_grace * 60)
  {
    catch_tell(_LANG_IDLE_KICKED);
    if (_player)
      catch(_player->save_me());
    catch(save_me());
    dest_me();
    return;
  }
}

// linkdead getters used by the login flow to decide silent takeover vs
// "already playing" prompt.
nomask int query_linkdead() { return linkdead; }
nomask int query_linkdead_at() { return linkdead_at; }
nomask int query_linkdead_remaining()
{
  if (!linkdead)
    return 0;
  return (idle_grace * 60) - (time() - linkdead_at);
}

// Fires when the grace period expires with no reconnect. Destructs the
// user + player + removes it from USER_HANDLER via the dest_me chain.
nomask void linkdead_timeout()
{
  // Someone may have reconnected and cleared the flag; if so, nothing
  // to do.
  if (!linkdead)
    return;
  dest_me();
}

// Called by the login flow on the NEW user object after it detected an
// existing player of the same name: a linkdead one, or, with takeover, one
// whose session is still connected and is thrown out. Transfers ownership of
// the old player from old_user to this new user and destructs old_user
// cleanly, which closes its connection.
nomask int reattach_from(object old_user, varargs int takeover)
{
  object old_player;

  if (!SECURE->valid_progname("/lib/core/login"))
    return 0;

  if (!old_user || (!takeover && !old_user->query_linkdead()))
    return 0;

  if (takeover)
    catch(old_user->catch_tell(_LANG_USER_TAKEN_OVER));

  old_player = old_user->player();
  if (!old_player)
    return 0;

  // Steal the player pointer BEFORE destructing old_user, so old_user's
  // dest_me does not cascade into destroying the player.
  _player = old_player;
  _player_name = _player->query_name();
  _player->set_user_ob(this_object());
  old_user->_clear_player();
  old_user->_clear_linkdead();
  old_user->dest_me();

  return 1;
}

// Helpers used only during reattach handoff. Guarded so nothing else can
// call them.
nomask void _clear_player()
{
  if (!SECURE->valid_progname("/lib/core/login"))
    return;
  _player = nil;
  _player_name = "";
}

nomask void _clear_linkdead()
{
  if (!SECURE->valid_progname("/lib/core/login"))
    return;
  linkdead = 0;
  linkdead_at = 0;
  if (linkdead_handle)
    remove_call_out(linkdead_handle);
  linkdead_handle = 0;
}

nomask void save_me()
{
  if (!account_name || (account_name == ""))
    return;

  save_object(USERS_SAVE_DIR + account_name[0..0] + "/" + account_name + ".o", 1);
}

nomask int restore_me(varargs string account)
{
  if (!SECURE->valid_progname("/lib/core/login") &&
      !SECURE->valid_progname("/lib/core/secure/finger"))
    return 0;

  if (account)
    account_name = account;

  if (!account_name || (account_name == ""))
    return 0;

  return restore_object(USERS_SAVE_DIR + account_name[0..0] + "/"  + account_name + ".o", 1);
}

void send_message(string str)
{
  if (str == nil)
    return;

  // everything a connection is told passes through here, which is the whole
  // reason a snoop needs no support from the driver
  if (_snooped_by)
    _snooped_by->send_message(str);

  ::send_message(str);

  // repaint the interface after what the game has just said, unless this is
  // the interface itself being sent
  if (!ui_in_use() && ui_wanted())
    ui_schedule();
}

// called from the driver

// When the output buffer has emptied, message_done() will be called in
// the user object.
// void message_done()
// {
// }

// the skeleton of this function started taking the melville received_message
// as the general idea, but I think it will change a lot with time
static void receive_message(string str)
{
  string tmp_redirect_func;
  object tmp_redirect_obj;
  mixed  tmp_redirect_args;
  string verb;
  string params;
  string * pieces;
  mixed * old_context;
  int i;

  timestamp = time();

  // the watcher sees both halves of the conversation, so a typed line is
  // marked to tell it apart from what the game answers
  if (_snooped_by && strlen(str))
    _snooped_by->send_message("[" + (_player_name ? _player_name : "?") +
                              "] " + str + "\n");

  // restore the original echo value
  if (echo == 0)
  {
    echo = 1;
    ::send_message(1);
  }

  // avatar object has been destroyed somehow... should not happen, but
  // let's check just in case
  if (!_player && _player_name)
  {
    stderr(" ~~~ user::receive_message() without player object, disconnecting\n");

    // I tried to restore the player object here, but we have to repeat the process 
    // done in login::begin, user::start and player::start, too many things could
    // go wrong, so I think it is better just to disconnect the user

    write(_LANG_USER_PLAYER_RESTORE_ERROR);
    // dest_me will try to destruct both the player and user (this object) objects
    dest_me();
    return;
  }

  // input_to redirection
  if (redirect_input_ob)
  {
    stderr(" ~~~ user::receive_message() with input_to()\n");

    // the new line has content, so we have a new this_player()
    // preserve current context
    old_context = MUDOS->query_execution_context();

    MUDOS->set_current_verb("");
    MUDOS->set_current_command("");
    MUDOS->set_notify_fail_msg("");
    // to have this_player() inside an input_to redirection
    MUDOS->set_initiator_user(this_object());
    MUDOS->set_initiator_object(this_object()->player() ? this_object()->player() : this_object());

    rlimits (MAX_USER_DEPTH; MAX_USER_TICKS)
    {

      tmp_redirect_obj  = redirect_input_ob;
      tmp_redirect_func = redirect_input_function;
      tmp_redirect_args = redirect_input_args;

      redirect_input_ob       = nil;
      redirect_input_function = "";
      redirect_input_args     = ({ });

      call_other(tmp_redirect_obj, tmp_redirect_func, str, tmp_redirect_args...);

      if (!redirect_input_ob) 
        // && this_object() && this_object()->query_show_prompt())
      {
        show_prompt();
        write_prompt();
      }

    } // rlimits

    // restore the context when the input was redirected
    MUDOS->restore_execution_context(old_context);

    stderr(" ~~~ end user::receive_message() with input_to()\n");
    return;
  }

  // old ccmudlib process_input content

  // Taniwha crash workround
  // if ( !strsrch(str, "%^") )
  //   return;

  // while ( str[<1..<1] == " " )
  //    str = str[0..<2];
  str = trim(str);

  stderr(" ~~~ user::receive_message()\n");

  // the new line has content, so we have a new this_player()
  // preserve current context
  old_context = MUDOS->query_execution_context();

  MUDOS->set_current_verb("");
  MUDOS->set_current_command("");
  MUDOS->set_notify_fail_msg("");
  MUDOS->set_initiator_user(this_object());
  MUDOS->set_initiator_object(this_object()->player() ? this_object()->player() : this_object());

  rlimits (MAX_USER_DEPTH; MAX_USER_TICKS)
  {
    // if we sent an empty line, we don't want to do anything
    if (!strlen(str) || str == "\n")
    {
      show_prompt();
      write_prompt();
      return;
    }

    if (strlen(str) > INPUT_MAX_STRLEN)
    {
      str = str[0..INPUT_MAX_STRLEN];
      write(_LANG_USER_COMMAND_TOO_LONG);
    }

    // Ok, my stuff: (Baldrick)

    if (_player)
    {
      // Might as well move this here too
      if (str[0] == '.')
      {
        this_object()->set_trivial_action();
        str = _player->expand_history(str[1..]);
      }
      else
      {
        // Bishop - adding history
        _player->add_history( str );
      }
    }

    sscanf(str, "%s %s", verb, params);

    if (!verb)
      verb = str;

    // First the aliases
    if (_player &&
       !_player->query_link() &&
       !_player->exec_alias(verb, params))
    {
      // if no alias found, continue
      if (_player) _player->action_check(str);
      if (_player) _player->lower_check(str);
    }
    
  } // rlimits

  // restore the context when the message was received
  MUDOS->restore_execution_context(old_context);

  stderr(" ~~~ end user::receive_message()\n");
}

void set_account_name(string str)
{
  // for safety reasons, we allow set_account_name only to be called from /lib/core/login
  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  if (account_name != "")
    return; // changing account name is not allowed

  account_name = str;
}

string query_account_name() { return account_name; }
string query_email() { return account_name; }
void set_real_name(string str) { real_name = str; }
string query_real_name() { return real_name; }
void set_birthday(string str) { birthday = str; }
string query_birthday() { return birthday; }
void set_location(string str) { location = str; }
string query_location() { return location; }

string * query_player_list() { return player_list; }

void add_player(string name)
{
  if (member_array(name, player_list) != -1)
    return;

  player_list += ({ name });
}

void remove_player(string name)
{
  player_list -= ({ name });
}

string query_last_on_from() { return last_on_from; }
int query_start_time() { return start_time; }
int query_last_connection() { return last_connected; }
void update_last_connection()
{
  last_connected = time();
  save_me();
}

// query_idle - determine how many seconds an interactive player has been idle
// int query_idle( object ob );
// Query how many seconds a player object (ob) has been idling.
nomask int query_idle()
{
  return time() - timestamp;
}

// functions for the point of view (pov, how to perceive other characters)
int query_pov() { return pov; }
void set_pov(int i) 
{ 
  if ((i >= 0) && (i < sizeof(POV_TYPES))) 
    pov = i;
}
string query_pov_name() { return POV_TYPES[pov]; }
void set_pov_name(string s) 
{ 
  int i;

  if ((i = member_array(s, POV_TYPES)) != -1)
    pov = i;
}

mixed * stats()
{
  return ({
    ({ "Account Name", account_name }),
    ({ "Player Name (nosave)", _player_name }),
    ({ "Timestamp (nosave)", timestamp, }),
    ({ "Last On From", last_on_from }),
    ({ "Verbose", !brief, }),
    ({ "Point of view (pov)", pov }),
          }) + help::stats() +
               communicate::stats() +
               inform::stats() +
               prompt::stats() +
               role::stats() +
               security::stats() +
               notifications::stats() +
               ui::stats() +
               editor::stats() +
               obj::stats();
}
