
/*
 * Props component.
 *
 * Owns the per-location list of prop instances and their runtime
 * state. The handler at /lib/handlers/props.c is the catalogue / plan
 * oracle; this component is the executor that holds the state and
 * runs the verbs.
 *
 * Instance shape (one mapping per attached prop):
 *
 *   ([
 *     PROP_FIELD_TYPE:      "chair",
 *     PROP_FIELD_ID:        "throne",   // optional
 *     PROP_FIELD_OVERRIDES: ([ ... ]),  // design-time, set by builder
 *     PROP_FIELD_STATE:     ([ ... ]),  // runtime, mutated by handlers
 *   ])
 *
 * Persistence: rides the symmetric pull-on-save flow established by
 * commit f89f73de. The full instance array (including each `state`)
 * goes through the autoload channel under the namespaced key
 * `props_instances`.
 */

#include <room/location.h>
#include <room/prop.h>
#include <translations/props.h>
#include <translations/filler.h>
#include <translations/language.h>
#include <common/frames.h>

inherit component "/lib/location/component.c";

private mapping * props_instances;

// prototypes
private mapping  _find_unique_match(string str);
private string * _instance_plurals(mapping inst);
private string   _instance_long(mapping inst);
private mapping * _find_matching_instances(string str);
private string   _strip_filler(string str);
private mapping * _auto_target_instances(string verb);
private mapping * _instances_with_verb(string verb);
private int      _verb_known_here(string verb);
private string   _missing_target_message(string verb);
private mapping  _find_by_handle(string handle);
private int      _str_matches_instance(string str, mapping inst);
private mapping  _instance_spec(mapping spec, mapping ov, string canonical);
private int      _execute_generic(mapping spec, mapping inst, string args);
private int      _yields_to_skill(string verb);
private string   _render_msg(string template, mixed arg);
private void     _update_light();
private string   _instance_material(mapping inst);
private mapping  _group_instances_by_type_material();
private string   _group_noun_phrase(mapping * insts);
private string   _compose_group_sentence(mapping * insts);
private string   _compose_prose();
string           query_actions_hint(mapping inst);

// ************************************************************
//  Lifecycle
// ************************************************************

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_PROPS);
  props_instances = ({ });

  // Hidden-inventory-item discipline (same pattern as
  // /lib/room/items/door.c): empty name so pretty_short returns ""
  // and the contents listing skips us, plus reset_get/reset_drop as
  // a safety net.
  set_name("");
  reset_get();
  reset_drop();
}

void dest_me()
{
  // Chain to the inherited dest_me so the clone actually destructs.
  // Without this, `update here` (which dest_me's the location's
  // inventory) leaves orphan props component clones lingering — each
  // call accumulates another stale dispatcher in the same room.
  props_instances = ({ });
  ::dest_me();
}

// The component lives inside the location's _inventory so DGD's
// canonical move/init pass registers our verbs for every living that
// enters. add_action(func, verb) only routes when this_object() is in
// the player's environment; staying in components[] alone leaves the
// actions unreachable. This places us in BOTH lists — components[]
// for hook dispatch and queries, _inventory for action registration.
void initialize(object loc)
{
  component::initialize(loc);
  if (loc && environment(this_object()) != loc)
    move(loc);
  _update_light();
}

// The light the props give the location: this component stands in its
// inventory, so its own light (set_light) is added to the location's. Every
// instance adds what its type's PROP_TYPE_LIGHT gives for each truthy state
// field. Called whenever an instance or its state changes.
private void _update_light()
{
  int i, j, total;

  total = 0;
  for (i = 0; i < sizeof(props_instances); i++)
  {
    mapping spec, light, st;
    string * keys;

    spec = handler("props")->query_type_spec(props_instances[i][PROP_FIELD_TYPE]);
    if (!spec || !mappingp(light = spec[PROP_TYPE_LIGHT]))
      continue;
    st = props_instances[i][PROP_FIELD_STATE];
    if (!st)
      continue;
    keys = map_indices(light);
    for (j = 0; j < sizeof(keys); j++)
      if (st[keys[j]])
        total += light[keys[j]];
  }

  if (total != query_my_light())
    set_light(total);
}

// Clear any state fields on attached instances whose value is the
// leaving living's name. Covers occupancy-style state that would
// otherwise persist as a ghost after the living moved away without
// running the reverse verb.
void event_exit(object ob, varargs string msg, object dest, mixed avoid)
{
  string leaver;
  int i;

  if (!living(ob)) return;
  leaver = ob->query_name();
  if (!leaver || !strlen(leaver)) return;

  for (i = 0; i < sizeof(props_instances); i++)
  {
    mapping st;
    string * keys;
    int j;

    st = props_instances[i][PROP_FIELD_STATE];
    if (!st) continue;

    keys = map_indices(st);
    for (j = 0; j < sizeof(keys); j++)
      if (stringp(st[keys[j]]) && st[keys[j]] == leaver)
        st[keys[j]] = nil;
  }
}

string * query_alias()
{
  string * ret;
  int i, j;

  ret = ({ });
  for (i = 0; i < sizeof(props_instances); i++)
  {
    mapping inst;
    mapping spec;
    string * ids;
    string material_phrase;
    string mat_id;

    inst = props_instances[i];
    spec = (mapping)handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
    if (!spec) continue;

    ids = (string *)handler("props")->query_id_list(inst[PROP_FIELD_TYPE]);
    if (!ids) ids = ({ });
    // the words this instance adds of its own
    if (inst[PROP_FIELD_OVERRIDES] &&
        pointerp(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_IDS]))
      ids += inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_IDS];

    material_phrase = "";
    mat_id = _instance_material(inst);
    if (mat_id && strlen(mat_id))
      material_phrase = (string)table("materials")->query_material_phrase(mat_id);

    for (j = 0; j < sizeof(ids); j++)
    {
      string id;
      id = ids[j];
      if (member_array(id, ret) == -1)
        ret += ({ id });

      if (strlen(material_phrase))
      {
        string composed;
        composed = _LANG_PROPS_ID_WITH_MATERIAL;
        if (member_array(composed, ret) == -1)
          ret += ({ composed });
      }
    }
  }

  return ret;
}

// Count how many attached instances match `str` — used by the
// location's find_inv_match to inflate our reference in the parser's
// candidate list. That inflation is what lets the mudlib's standard
// numeric-disambiguation idiom (`mirar silla 2`, `sentarse silla 3`)
// work against a composite that carries N instances behind a single
// LPC object. Never trims a numeric suffix itself — the location
// strips before asking.
int count_matching_props(string str)
{
  int i, n;
  n = 0;
  for (i = 0; i < sizeof(props_instances); i++)
    if (_str_matches_instance(str, props_instances[i]))
      n++;
  return n;
}

// Same shape as query_alias but sourced from PROP_TYPE_NOUN_PLURAL —
// lets `find_match` recognise "sillas", "wooden chairs" etc.
string * query_plurals()
{
  string * ret;
  int i;

  ret = ({ });
  for (i = 0; i < sizeof(props_instances); i++)
  {
    mapping inst;
    mapping spec;
    string id;
    string material_phrase;
    string mat_id;

    inst = props_instances[i];
    spec = (mapping)handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
    if (!spec) continue;

    ret += _instance_plurals(inst) - ret;

    id = spec[PROP_TYPE_NOUN_PLURAL];
    if (!id || !strlen(id)) continue;

    if (member_array(id, ret) == -1)
      ret += ({ id });

    material_phrase = "";
    mat_id = _instance_material(inst);
    if (mat_id && strlen(mat_id))
      material_phrase = (string)table("materials")->query_material_phrase(mat_id);

    if (strlen(material_phrase))
    {
      string composed;
      composed = _LANG_PROPS_ID_WITH_MATERIAL;
      if (member_array(composed, ret) == -1)
        ret += ({ composed });
    }
  }

  return ret;
}

// present() and other id-driven parser paths call this. The default
// from /lib/core/basic/id.c reads private `alias` / `plurals` arrays
// we don't populate; delegate to our dynamic accessors instead.
int id(string str)
{
  if (!str || !strlen(str)) return 0;
  if (member_array(str, query_alias()) != -1) return 1;
  if (member_array(str, query_plurals()) != -1) return 1;
  return 0;
}

int id_plural(string str)
{
  if (!str || !strlen(str)) return 0;
  return member_array(str, query_plurals()) != -1;
}

// Serving find_match's per-target long lookup: when a player types
// `mirar silla` and find_match matches the component (through
// query_alias / query_plurals / id), look and examine call this to
// render the description. Delegates to the same prop resolution
// logic hook_long uses on the str-provided branch.
string long(varargs string str, int dark)
{
  mapping inst;
  string ret;
  int i;

  if (!str || !strlen(str)) return "";

  // a plural word describes every instance it names, one after another,
  // as looking at a plural describes every object it names
  if (id_plural(str))
  {
    ret = "";
    for (i = 0; i < sizeof(props_instances); i++)
      if (member_array(str, _instance_plurals(props_instances[i])) != -1)
        ret += _instance_long(props_instances[i]);
    if (strlen(ret))
      return ret;
  }

  inst = _find_unique_match(str);
  if (!inst) return "";

  return _instance_long(inst);
}

// The description of one instance, headed by its name and followed by
// what can be done with it.
private string _instance_long(mapping inst)
{
  mapping spec;
  string desc, hint;
  string noun, mat_id, material_phrase, id, header;

  desc = (string)handler("props")->query_type_long(
           inst[PROP_FIELD_TYPE],
           inst[PROP_FIELD_OVERRIDES],
           inst[PROP_FIELD_STATE],
           inst[PROP_FIELD_ID]);
  if (!desc || !strlen(desc)) return "";

  if (desc[strlen(desc) - 1] != '\n')
    desc += "\n";
  desc = wrap(desc, (this_user() ? this_user()->query_cols() : 79), 1);

  spec = (mapping)handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
  // an instance that says how it is named heads its description with that
  if (inst[PROP_FIELD_OVERRIDES] &&
      stringp(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_SHORT]))
    desc = capitalize(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_SHORT]) +
           ".\n" + desc;
  else if (spec)
  {
    noun = spec[PROP_TYPE_NOUN];
    if (noun && strlen(noun))
    {
      mat_id = _instance_material(inst);
      // a type that hides its material hides it here too, or examining a
      // cobweb answers "Cobweb of cloth"
      material_phrase = (mat_id && strlen(mat_id) &&
                         !spec[PROP_TYPE_HIDE_MATERIAL])
        ? (string)table("materials")->query_material_phrase(mat_id)
        : "";
      // and its colour, as in the room's list of props
      if (inst[PROP_FIELD_OVERRIDES] &&
          stringp(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_COLOUR]))
      {
        string colour;

        colour = inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_COLOUR];
        noun = _LANG_PROPS_NOUN_WITH_COLOUR;
      }
      id = noun;
      header = strlen(material_phrase)
        ? _LANG_PROPS_ID_WITH_MATERIAL
        : noun;
      desc = capitalize(header) + ".\n" + desc;
    }
  }

  hint = query_actions_hint(inst);
  if (strlen(hint))
    desc += hint + "\n";

  return desc;
}

// Overridden to return "" — the component has no visible short of
// its own; if look.c later tries to prepend one for a matched prop
// it should skip the empty result.
string short(varargs int dark)
{
  return "";
}

// ************************************************************
//  Persistence
// ************************************************************

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "props_instances": props_instances, ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!undefinedp(args["props_instances"]))
    props_instances = args["props_instances"];
}

// ************************************************************
//  Builder API — called by the `props` cmd and never during
//  the conversion path.
// ************************************************************

/*
 * Append a new instance. `id` may be nil (the builder cmd auto-generates
 * one when needed). State is seeded from the type's default_state.
 */
void add_prop_instance(string type, string id, mapping overrides)
{
  mapping default_state;
  mapping inst;

  if (!type || !strlen(type)) return;

  default_state = handler("props")->query_default_state(type);
  if (!default_state) default_state = ([ ]);

  inst = ([
    PROP_FIELD_TYPE:      type,
    PROP_FIELD_ID:        id,
    PROP_FIELD_OVERRIDES: overrides ? overrides : ([ ]),
    PROP_FIELD_STATE:     map_copy(default_state),
  ]);

  props_instances += ({ inst });
  _update_light();
}

/*
 * Drop the first instance whose id or (failing that) type matches
 * `handle`. Returns 1 on success, 0 if no match.
 */
int remove_prop_instance(string handle)
{
  int i;

  if (!handle || !strlen(handle)) return 0;

  for (i = 0; i < sizeof(props_instances); i++)
    if (props_instances[i][PROP_FIELD_ID] == handle ||
        props_instances[i][PROP_FIELD_TYPE] == handle)
    {
      props_instances = delete(props_instances, i, 1);
      _update_light();
      return 1;
    }

  return 0;
}

/*
 * Write a dotted-path entry inside an instance's overrides mapping, at any
 * depth (`material`, `props.nailed`, `messages.drink.msg_me`); the mappings
 * on the way are created when missing. Returns 1 on success.
 */
int set_override(string handle, string dotted_path, mixed value)
{
  mapping inst;
  mapping ov;
  string * parts;
  int i;

  inst = _find_by_handle(handle);
  if (!inst) return 0;

  parts = explode(dotted_path, ".");
  if (!sizeof(parts)) return 0;

  ov = inst[PROP_FIELD_OVERRIDES];
  if (!ov)
  {
    ov = ([ ]);
    inst[PROP_FIELD_OVERRIDES] = ov;
  }

  if (sizeof(parts) == 1)
  {
    ov[parts[0]] = value;
    return 1;
  }

  // deeper: walk down, each step a mapping we write into
  for (i = 0; i < sizeof(parts) - 1; i++)
  {
    if (!mappingp(ov[parts[i]]))
      ov[parts[i]] = ([ ]);
    ov = ov[parts[i]];
  }
  ov[parts[sizeof(parts) - 1]] = value;
  return 1;
}

/*
 * Write a single state field. Use reset_state() instead to wipe and
 * re-seed from the type's default_state. Returns 1 on success.
 */
int set_state(string handle, string field, mixed value)
{
  mapping inst;
  mapping st;

  inst = _find_by_handle(handle);
  if (!inst) return 0;

  st = inst[PROP_FIELD_STATE];
  if (!st)
  {
    st = ([ ]);
    inst[PROP_FIELD_STATE] = st;
  }

  st[field] = value;
  _update_light();
  return 1;
}

/*
 * Re-seed the instance state from the type's default_state, as if it
 * had just been added. For `props state <id> reset`. Returns 1 on
 * success.
 */
int reset_state(string handle)
{
  mapping inst;
  mapping default_state;

  inst = _find_by_handle(handle);
  if (!inst) return 0;

  default_state = handler("props")->query_default_state(inst[PROP_FIELD_TYPE]);
  if (!default_state) default_state = ([ ]);

  inst[PROP_FIELD_STATE] = map_copy(default_state);
  _update_light();
  return 1;
}

mapping * query_prop_instances() { return props_instances; }

mapping query_instance_by_id(string id)
{
  int i;

  if (!id) return nil;
  for (i = 0; i < sizeof(props_instances); i++)
    if (props_instances[i][PROP_FIELD_ID] == id)
      return props_instances[i];

  return nil;
}

mapping * query_instances_by_type(string type)
{
  mapping * ret;
  int i;

  ret = ({ });
  for (i = 0; i < sizeof(props_instances); i++)
    if (props_instances[i][PROP_FIELD_TYPE] == type)
      ret += ({ props_instances[i] });

  return ret;
}

// ************************************************************
//  Render
// ************************************************************

/*
 * Single composed line for the props section in look output, joining
 * the per-instance render_line strings with localized separators.
 * Returns "" when there is nothing to show.
 */
string query_props_section_string()
{
  mapping groups, first;
  string * keys;
  string * pieces;
  int i;
  int n;
  string line, suf;

  if (!sizeof(props_instances)) return "";

  groups = _group_instances_by_type_material();
  keys = map_indices(groups);
  pieces = ({ });
  for (i = 0; i < sizeof(keys); i++)
  {
    mapping * insts;
    string piece;

    insts = groups[keys[i]];
    piece = _group_noun_phrase(insts);
    if (!strlen(piece)) continue;

    // Groups collapse into one entry by construction; every instance
    // shares the same state signature, so a single suffix (singular
    // or plural, per group cardinality) describes the lot.
    first = insts[0];
    suf = (string)handler("props")->query_short_state_suffix(
            first[PROP_FIELD_TYPE], first[PROP_FIELD_STATE],
            sizeof(insts) > 1, first[PROP_FIELD_OVERRIDES]);
    if (strlen(suf))
      piece += suf;

    pieces += ({ piece });
  }

  n = sizeof(pieces);
  if (!n) return "";

  if (n == 1)
    line = pieces[0];
  else if (n == 2)
    line = pieces[0] + _LANG_PROPS_LIST_AND + pieces[1];
  else
    line = implode(pieces[0..n-2], _LANG_PROPS_LIST_SEPARATOR) +
           _LANG_PROPS_LIST_AND + pieces[n-1];

  return _LANG_PROPS_SECTION_HEADER + " " + line + _LANG_PROPS_LIST_TERMINATOR;
}

// ************************************************************
//  Hooks
// ************************************************************

mapping query_hooks()
{
  return ([ "long": HOOK_PRIORITY_DYNAMIC ]);
}

/*
 * Returns the comma-joined list of verbs accepted by this instance:
 * `"climb, lean, smell"`. Empty string when the instance has no
 * actions. One verb per action — the canonical action id, which
 * matches the first element of PROP_SPEC_VERBS when that field
 * lands.
 *
 * Raw data shape; callers that need the player-facing hint wrap it
 * via query_actions_hint(), coder cmds consume this directly.
 * `available_only` lists only the actions that would do something
 * right now, for the player's "you can" line; coders see them all.
 */
string query_action_verbs(mapping inst, varargs int available_only)
{
  string * verbs;

  if (!inst) return "";

  // primary_only=1 -> one verb per action (the first of each
  // PROP_SPEC_VERBS array) so the hint doesn't echo every synonym.
  // init() still uses the unfiltered list to register all of them
  // with add_action.
  verbs = handler("props")->query_supported_verbs(
            inst[PROP_FIELD_TYPE],
            inst[PROP_FIELD_OVERRIDES],
            1,
            available_only ?
              (inst[PROP_FIELD_STATE] ? inst[PROP_FIELD_STATE] : ([ ])) : nil);

  if (!verbs || !sizeof(verbs)) return "";

  return implode(verbs, _LANG_PROPS_LIST_SEPARATOR);
}

/*
 * Player-facing hint line shown under `look <prop>`:
 * `"You can: climb, lean, smell."`, or nothing when there is nothing
 * to do with it right now.
 */
string query_actions_hint(mapping inst)
{
  string verbs;

  verbs = query_action_verbs(inst, 1);
  if (!strlen(verbs))
    return "";

  return _LANG_PROPS_YOU_CAN + verbs + _LANG_PROPS_LIST_TERMINATOR;
}

// What the prop a word names smells, sounds, tastes or feels like, for the
// sense commands: the instance's own text, else its type's. Nil when no prop
// here answers to the word or it has nothing for that sense.
string query_sense(string sense, varargs string word)
{
  mapping inst, spec, ov;

  if (!word || !strlen(word))
    return nil;

  inst = _find_unique_match(word);
  if (!inst)
    return nil;

  ov = inst[PROP_FIELD_OVERRIDES];
  if (mappingp(ov) && mappingp(ov[PROP_OVERRIDE_SENSES]) &&
      ov[PROP_OVERRIDE_SENSES][sense])
    return ov[PROP_OVERRIDE_SENSES][sense];

  spec = (mapping)handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
  if (spec && mappingp(spec[PROP_TYPE_SENSES]))
    return spec[PROP_TYPE_SENSES][sense];

  return nil;
}

/*
 * Reduce contract for long: receive ({ str, dark }).
 *
 * - No str -> no contribution. The props section is rendered separately
 *   by location.c via query_props_section_string(), inserted between
 *   the exit list and the inventory. We do not duplicate it inside
 *   the long body.
 * - With a str matching an instance -> return the prop's long with
 *   HOOK_EXCLUSIVE so the room body is replaced. We append a
 *   "You can: …" hint line so the player can discover what verbs
 *   the prop accepts.
 */
mixed hook_long(mixed * args)
{
  string str;
  mapping inst;
  string desc;
  string hint;

  if (!args || sizeof(args) < 1) return "";
  str = args[0];

  // No target: contribute the composed prose describing every
  // attached instance. This is what folds the "You see:" section
  // into the room body — the location no longer inserts it as a
  // separate line.
  if (!str || !strlen(str))
    return _compose_prose();

  inst = _find_unique_match(str);
  if (!inst) return "";

  desc = handler("props")->query_type_long(
           inst[PROP_FIELD_TYPE],
           inst[PROP_FIELD_OVERRIDES],
           inst[PROP_FIELD_STATE],
           inst[PROP_FIELD_ID]);

  if (!desc || !strlen(desc)) return "";

  hint = query_actions_hint(inst);
  if (strlen(hint))
    desc += "\n" + hint;

  return ({ HOOK_EXCLUSIVE, desc });
}

// Returns the material identifier for this instance — the
// per-instance override.material if set, else the type's default.
// May return "" or nil if neither is defined.
private string _instance_material(mapping inst)
{
  mapping ov;
  mapping spec;

  ov = inst[PROP_FIELD_OVERRIDES];
  if (ov && ov[PROP_OVERRIDE_MATERIAL])
    return ov[PROP_OVERRIDE_MATERIAL];

  spec = handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
  return spec ? spec[PROP_TYPE_DEFAULT_MATERIAL] : nil;
}

// Canonical signature of the truthy state fields for an instance.
// Instances with the same signature share the same visible state
// (state suffixes look identical), so we collapse them in the same
// group. Sorted for order-independence.
private string _state_signature(mapping state)
{
  string * keys;
  string * pairs;
  int i;

  if (!state) return "";

  keys = map_indices(state);
  pairs = ({ });
  for (i = 0; i < sizeof(keys); i++)
  {
    if (!state[keys[i]]) continue;
    pairs += ({ keys[i] + "=" + ("" + state[keys[i]]) });
  }

  return implode(sort_array(pairs), ",");
}

// Groups every attached instance by (type, material, state
// signature) into a mapping. Same-state siblings collapse into one
// group so plural groups can render a shared state suffix; instances
// with differing state land in separate groups so each keeps its
// own flavour.
private mapping _group_instances_by_type_material()
{
  mapping groups;
  int i;

  groups = ([ ]);
  for (i = 0; i < sizeof(props_instances); i++)
  {
    mapping inst;
    string key;
    string mat;

    inst = props_instances[i];
    mat = _instance_material(inst);
    // instances of another colour are told apart, so they do not group
    key = inst[PROP_FIELD_TYPE] + ":" + (mat ? mat : "") + ":" +
          _state_signature(inst[PROP_FIELD_STATE]) + ":" +
          (inst[PROP_FIELD_OVERRIDES] &&
           stringp(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_COLOUR]) ?
           inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_COLOUR] : "") + ":" +
          (inst[PROP_FIELD_OVERRIDES] &&
           stringp(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_SHORT]) ?
           inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_SHORT] : "");
    if (!groups[key])
      groups[key] = ({ });
    groups[key] += ({ inst });
  }

  return groups;
}

// Composes the noun phrase for a group of instances — article or
// count word, noun (singular or plural), material phrase — via the
// language template. No trailing period, no state suffixes.
private string _group_noun_phrase(mapping * insts)
{
  mapping first;
  mapping spec;
  int count, gender;
  string mat_id;
  string material_phrase, noun, count_word, phrase;

  count = sizeof(insts);
  first = insts[0];
  spec = handler("props")->query_type_spec(first[PROP_FIELD_TYPE]);
  if (!spec) return "";

  // an instance that says how it is named is named so (see the grouping key),
  // and a group of them by its plural
  if (first[PROP_FIELD_OVERRIDES] &&
      stringp(first[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_SHORT]))
  {
    if (count > 1 && stringp(first[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_PLURAL]))
      return query_num(count, 99) + " " +
             first[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_PLURAL];
    return first[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_SHORT];
  }

  gender = spec[PROP_TYPE_GENDER];

  mat_id = _instance_material(first);
  if (mat_id && strlen(mat_id) && !spec[PROP_TYPE_HIDE_MATERIAL])
    material_phrase = (string)table("materials")->query_material_phrase(mat_id);
  else
    material_phrase = "";

  noun = spec[count == 1 ? PROP_TYPE_NOUN : PROP_TYPE_NOUN_PLURAL];
  if (!noun || !strlen(noun))
    noun = spec[PROP_TYPE_SHORT_KEY];  // last-ditch fallback

  // the group shares its colour, if it has one (see the grouping key)
  if (first[PROP_FIELD_OVERRIDES] &&
      stringp(first[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_COLOUR]))
  {
    string colour;

    colour = first[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_COLOUR];
    if (count > 1)
      colour = pluralize(colour);
    noun = _LANG_PROPS_NOUN_WITH_COLOUR;
  }

  if (count == 1)
  {
    handler("props")->set_gender(gender);
    count_word = (string)handler("props")->query_numeral(_LANG_PROPS_AFTER_COUNT_WORD);
  }
  else
  {
    count_word = query_num(count, 99);
  }

  phrase = strlen(material_phrase) ?
             _LANG_PROPS_NOUN_PHRASE :
             _LANG_PROPS_NOUN_PHRASE_NO_MATERIAL;

  return phrase;
}

// Composes one sentence for a group of same-(type, material, state)
// instances. Singleton groups use the type's full long description
// (same as `look <prop>`), which carries state suffixes. Plural
// groups use the composed noun phrase + a single state-suffix tail
// (state is uniform across the group by construction).
private string _compose_group_sentence(mapping * insts)
{
  mapping first;
  string ret, tail;

  if (!sizeof(insts)) return "";
  first = insts[0];

  if (sizeof(insts) == 1)
  {
    ret = (string)handler("props")->query_type_long(
            first[PROP_FIELD_TYPE],
            first[PROP_FIELD_OVERRIDES],
            first[PROP_FIELD_STATE],
            first[PROP_FIELD_ID]);
    if (!ret || !strlen(ret))
      return "";
    return ret;
  }

  ret = _group_noun_phrase(insts);
  if (!strlen(ret)) return "";
  ret = capitalize(ret) + ".";

  // Apply the type's state-suffix tail once for the whole group —
  // every instance in this group carries the same state signature,
  // so a single tail describes the lot. Plural flag picks the
  // plural suffix variant when the type defines one.
  tail = (string)handler("props")->query_state_suffixes(
           first[PROP_FIELD_TYPE], first[PROP_FIELD_STATE],
           sizeof(insts) > 1, first[PROP_FIELD_OVERRIDES]);
  if (strlen(tail))
    ret += tail;

  return ret;
}

// Walks props_instances, groups by (type, material), delegates each
// group to _compose_group_sentence, joins with a space, prepends a
// leading space so the concat combinator inserts a natural separator
// between components' contributions.
private string _compose_prose()
{
  mapping groups;
  string * keys;
  string ret;
  int i;

  if (!sizeof(props_instances)) return "";

  groups = _group_instances_by_type_material();
  ret = "";
  keys = map_indices(groups);
  for (i = 0; i < sizeof(keys); i++)
  {
    string sentence;
    sentence = _compose_group_sentence(groups[keys[i]]);
    if (!strlen(sentence)) continue;
    if (strlen(ret))
      ret += " " + sentence;
    else
      ret = sentence;
  }

  return strlen(ret) ? " " + ret : "";
}

// ************************************************************
//  Verb registration
// ************************************************************

/*
 * Returns the union of verbs every attached instance supports. The
 * component itself consumes this in init() to register the verbs
 * directly on itself; the location no longer mediates verb routing.
 */
string * query_all_supported_verbs()
{
  string * seen;
  int i, j;

  seen = ({ });
  if (!sizeof(props_instances)) return seen;

  for (i = 0; i < sizeof(props_instances); i++)
  {
    string * verbs;

    verbs = handler("props")->query_supported_verbs(
              props_instances[i][PROP_FIELD_TYPE],
              props_instances[i][PROP_FIELD_OVERRIDES]);
    if (!verbs) continue;

    for (j = 0; j < sizeof(verbs); j++)
      if (member_array(verbs[j], seen) == -1)
        seen += ({ verbs[j] });
  }

  return seen;
}

/*
 * Standard DGD init() pass. Runs once per living entering the
 * location (since the component sits in the location's _inventory,
 * the canonical move/init dance reaches us). Registers every
 * supported verb to dispatch through do_prop_action.
 *
 * add_action(func, verb) for the same (player, object, func, verb)
 * is idempotent in DGD — calling init() repeatedly does not produce
 * duplicate registrations.
 */
void init()
{
  string * verbs;
  int i;

  verbs = query_all_supported_verbs();
  if (!verbs) return;

  for (i = 0; i < sizeof(verbs); i++)
    add_action("do_prop_action", verbs[i]);
}

/*
 * Re-publish our verbs to every living already in the location after
 * a mutation that changes the supported set (props add / remove /
 * set on actions). Self-move within the same env triggers the
 * canonical _inv_remove + _inv_add + init pass: every living in the
 * location calls init() on us again (with this_player = that
 * living), and add_action re-runs against the new verb set.
 *
 * Uses move() instead of the lower-level MUDOS->set_initiator_object
 * trick so the refresh is driven by the same machinery the driver
 * uses when an object naturally enters a room.
 */
void refresh_actions()
{
  object loc;

  loc = environment(this_object());
  if (!loc) return;

  move(loc);
}

/**
 * Whether the generic action `verb` would go ahead on an instance: nothing
 * blocks it and its state is what the action asks for. A custom action is
 * always taken as ready, since only its blueprint knows.
 */
private int _ready_for(mapping inst, string verb)
{
  string canonical;
  mixed * plan;
  mapping spec, st, ov_props, match;
  string * flags, * keys;
  mixed expected;
  int i;

  canonical = handler("props")->query_canonical_action(
                inst[PROP_FIELD_TYPE], verb);
  plan = canonical
       ? handler("props")->query_action_plan(inst[PROP_FIELD_TYPE], canonical)
       : nil;
  if (!plan || sizeof(plan) < 2 || plan[0] != PROP_PLAN_GENERIC)
    return 1;

  spec = plan[1];
  st = inst[PROP_FIELD_STATE] ? inst[PROP_FIELD_STATE] : ([ ]);
  ov_props = inst[PROP_FIELD_OVERRIDES]
           ? inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_PROPS] : nil;

  flags = spec[PROP_SPEC_BLOCKED_BY] ? spec[PROP_SPEC_BLOCKED_BY] : ({ });
  for (i = 0; i < sizeof(flags); i++)
    if (st[flags[i]] || (ov_props && ov_props[flags[i]]))
      return 0;

  flags = spec[PROP_SPEC_REQUIRES_STATE] ? spec[PROP_SPEC_REQUIRES_STATE] : ({ });
  for (i = 0; i < sizeof(flags); i++)
    if (!st[flags[i]])
      return 0;

  flags = spec[PROP_SPEC_REQUIRES_STATE_UNSET]
        ? spec[PROP_SPEC_REQUIRES_STATE_UNSET] : ({ });
  for (i = 0; i < sizeof(flags); i++)
    if (st[flags[i]])
      return 0;

  match = spec[PROP_SPEC_REQUIRES_STATE_MATCH]
        ? spec[PROP_SPEC_REQUIRES_STATE_MATCH] : ([ ]);
  keys = map_indices(match);
  for (i = 0; i < sizeof(keys); i++)
  {
    expected = match[keys[i]];
    if (expected == PROP_VALUE_PLAYER_NAME)
      expected = this_player()->query_name();
    if (st[keys[i]] != expected)
      return 0;
  }

  return 1;
}

// The first of several matching instances ready for `verb`, or the first of
// them when none is.
private mapping _first_ready(mapping * matches, string verb)
{
  int i;

  for (i = 0; i < sizeof(matches); i++)
    if (_ready_for(matches[i], verb))
      return matches[i];

  return matches[0];
}

// ************************************************************
//  Action dispatcher
// ************************************************************

/*
 * Single entry point registered for every supported verb. Resolves
 * the target, asks the handler for the action plan, and either runs
 * the generic executor or delegates to a custom blueprint.
 *
 * Returns 0 whenever the action cannot be satisfied, so any global
 * cmd registered for the same verb still has its chance.
 */
int do_prop_action(string str)
{
  string verb;
  string canonical;
  mapping * matches;
  mapping inst;
  mapping ov;
  mapping ov_actions;
  mixed * plan;
  string kind;
  mixed payload;

  // `verb` is what the player typed ("apagar", "encender", "light").
  // `canonical` is the action id the catalogue knows ("extinguish",
  // "light"). Resolution happens per-type below, after we know which
  // prop the str matched — a verb may belong to different canonical
  // actions across prop types.
  verb = query_verb();

  // left to a skill the player knows: nothing here, not even a notify_fail
  // that would hide the skill's own message
  if (_yields_to_skill(verb))
    return 0;

  matches = _find_matching_instances(str);

  // Bare-verb auto-resolve: when the player types `stand` with no
  // target, look for an instance whose action-plan requires the
  // player's name in one of its state fields (chair sit's stand
  // action requires occupant == this_player). That instance is the
  // one the player is on — reverse actions can find themselves.
  if (!sizeof(matches) && (!str || !strlen(str)))
    matches = _auto_target_instances(verb);

  // No prop is ready for the verb, but only one here knows it at all: that one
  // is meant, and its own message says why the action cannot be done now.
  if (!sizeof(matches) && (!str || !strlen(str)))
  {
    matches = _instances_with_verb(verb);
    if (sizeof(matches) != 1)
      matches = ({ });
  }

  if (!sizeof(matches))
  {
    // reading has its own command, with its own messages for a missing or
    // unknown target: stay out of its way
    if (member_array(verb, _LANG_PROPS_READ_VERBS) != -1)
      return 0;

    // bare verb that some prop here answers to: ask for the target
    if ((!str || !strlen(str)) && _verb_known_here(verb))
      notify_fail(_missing_target_message(verb) + "\n");
    else
      notify_fail(_LANG_PROPS_NO_TARGET + "\n");
    return 0;
  }

  // several props answer (two benches): the first one free for the action is
  // meant; with none free, the first, whose own message says why
  if (sizeof(matches) > 1)
    matches = ({ _first_ready(matches, verb) });

  inst = matches[0];

  canonical = handler("props")->query_canonical_action(
                inst[PROP_FIELD_TYPE], verb);

  // Membership in overrides.removed_actions marks the action as
  // stripped for this instance. The key is the canonical action id
  // (English) so an override written once applies across every
  // localised verb that dispatches to the same action.
  ov = inst[PROP_FIELD_OVERRIDES];
  if (ov && canonical)
  {
    ov_actions = ov[PROP_OVERRIDE_REMOVED_ACTIONS];
    if (ov_actions && ov_actions[canonical])
    {
      notify_fail(_LANG_PROPS_REMOVED_ACTION + "\n");
      return 0;
    }
  }

  plan = canonical
       ? handler("props")->query_action_plan(inst[PROP_FIELD_TYPE], canonical)
       : nil;

  // Fall back to the verb-keyed lookup if no canonical resolution —
  // covers pure-custom blueprints that route through query_action_plan's
  // "no table spec but custom present" path, where the verb is what
  // the blueprint's handle() will receive.
  if (!plan)
    plan = handler("props")->query_action_plan(inst[PROP_FIELD_TYPE], verb);

  if (!plan || sizeof(plan) < 2)
  {
    notify_fail(_LANG_PROPS_NO_HANDLER + "\n");
    return 0;
  }

  kind = plan[0];
  payload = plan[1];

  if (kind == PROP_PLAN_GENERIC)
    return _execute_generic(_instance_spec(payload, ov, canonical), inst, str);

  // PROP_PLAN_CUSTOM: payload is the blueprint
  return payload->handle(verb, str,
                         inst[PROP_FIELD_STATE],
                         inst[PROP_FIELD_OVERRIDES],
                         this_player(),
                         query_entity());
}

// ************************************************************
//  The generic executor
//
//  Implements the six declarative primitives from the data table:
//
//    1. blocked_by             — state[flag] OR overrides.props[flag] aborts
//    2. requires_state         — state[flag] must be set
//    3. requires_state_unset   — state[flag] must be unset (or equal to me)
//    4. requires_state_match   — state[flag] must equal expected value
//    5. set_state              — assign state[flag] = value
//    6. clear_state            — state[flag] = nil
//
//  Plus message output to player and room, and the instance's own text
//  when the action shows one (show_text, read from its overrides).
//
//  PROP_VALUE_PLAYER_NAME is the sentinel that resolves to
//  this_player()->query_name() at apply time, allowing table data to
//  refer to "the player who triggered the action".
// ************************************************************

/*
 * Render a prop message template. Prefers personalization tokens
 * ($mcname$, $mposs$, $mpronoun$, $lastarg$, …) via the
 * personalize_string efun so messages compose gender-agreeing prose
 * without the single-slot `%s` constraint. Legacy templates that still carry a
 * bare `%s` (no `$` tokens) fall back to sprintf for backward
 * compatibility — will retire once every catalogue entry is
 * migrated.
 *
 * `arg` is exposed as $lastarg$ inside the template — used for state
 * values ("who is sitting on this chair") that souls otherwise can't
 * see. Pass "" when the template has no state substitution.
 */
private string _render_msg(string template, mixed arg)
{
  object me;
  string arg_str, a, b;

  if (!template || !strlen(template)) return "";

  arg_str = stringp(arg) ? arg : (arg == nil ? "" : ("" + arg));

  // Legacy path: template uses %s, no souls tokens present. Detect
  // via explode instead of strsrch — the latter builds an internal
  // "%s" + substr + "%s" sscanf format that chokes when substr itself
  // is a format directive character.
  if (sizeof(explode(template, "$")) == 1 &&
      sizeof(explode(template, "%s")) > 1)
    return sprintf(template, arg_str);

  // Pre-substitute $lastarg$ ourselves — souls's own $lastarg$
  // resolves against its internal parser state (set by $arg:$ /
  // $ifarg:$ constructs), not the arg we pass in. Doing it here
  // makes the token behave like a straight "the caller's arg goes
  // here" slot from the props side. Loop over every occurrence via
  // sscanf so a leading/trailing $lastarg$ substitutes too (DGD's
  // explode strips boundary empties).
  while (sscanf(template, "%s$lastarg$%s", a, b) == 2)
  {
    // Capitalise if the token opens the sentence — arg_str is a
    // bare lowercase player name from state, and reads badly as
    // the first word of a message otherwise.
    string sub;
    sub = (a == "") ? capitalize(arg_str) : arg_str;
    template = a + sub + b;
  }

  me = this_player();
  if (!me) return template;

  // Resolve the pronoun / name / agreement tokens against the acting player via
  // the personalize_string efun (prop templates reference only $m*$ tokens).
  return personalize_string(template, me, me, arg_str);
}

/**
 * The action spec as this one instance runs it: the type's spec with the
 * instance's own texts for that action (overrides.messages.<action>) laid
 * over it. Only string messages are taken, so the overrides cannot change
 * what the action does, only what it says.
 *
 * @param spec      the type's spec for the action
 * @param ov        the instance's overrides, or nil
 * @param canonical the canonical action id, or nil
 * @return the spec to execute; the table's own mapping is never modified
 */
private mapping _instance_spec(mapping spec, mapping ov, string canonical)
{
  mapping texts, ret;
  string * keys;
  int i;

  if (!ov || !canonical || !mappingp(ov[PROP_OVERRIDE_MESSAGES]))
    return spec;

  texts = ov[PROP_OVERRIDE_MESSAGES][canonical];
  if (!mappingp(texts))
    return spec;

  ret = ([ ]) + spec;
  keys = map_indices(texts);
  for (i = 0; i < sizeof(keys); i++)
    if (member_array(keys[i], ({ PROP_SPEC_MSG_ME, PROP_SPEC_MSG_OTHERS,
                                 PROP_SPEC_BLOCKED_MSG, PROP_SPEC_MISSING_MSG,
                                 PROP_SPEC_MISSING_MATCH_MSG,
                                 PROP_SPEC_ALREADY_SET_MSG,
                                 PROP_SPEC_ALREADY_SELF_MSG })) != -1 &&
        stringp(texts[keys[i]]))
      ret[keys[i]] = texts[keys[i]];

  return ret;
}

private int _execute_generic(mapping spec, mapping inst, string args)
{
  mapping st;
  mapping ov;
  mapping ov_props;
  string * flags;
  int i;

  // Ensure state mapping exists and the instance points at it (so
  // mutations below are visible to the next save).
  st = inst[PROP_FIELD_STATE];
  if (!st)
  {
    st = ([ ]);
    inst[PROP_FIELD_STATE] = st;
  }

  ov = inst[PROP_FIELD_OVERRIDES];
  ov_props = ov ? ov[PROP_OVERRIDE_PROPS] : nil;

  // an action that shows the instance's text does nothing on one without it
  if (spec[PROP_SPEC_SHOW_TEXT] &&
      (!ov || !stringp(ov[spec[PROP_SPEC_SHOW_TEXT]]) ||
       !strlen(ov[spec[PROP_SPEC_SHOW_TEXT]])))
  {
    // no message of its own: let the verb fall through to the generic one
    if (!spec[PROP_SPEC_MISSING_MSG])
      return 0;
    write(_render_msg(spec[PROP_SPEC_MISSING_MSG], "") + "\n");
    return 1;
  }

  // 1. blocked_by — state OR static override.props
  flags = spec[PROP_SPEC_BLOCKED_BY];
  if (flags)
    for (i = 0; i < sizeof(flags); i++)
      if (st[flags[i]] || (ov_props && ov_props[flags[i]]))
      {
        if (spec[PROP_SPEC_BLOCKED_MSG])
          write(_render_msg(spec[PROP_SPEC_BLOCKED_MSG], "") + "\n");
        return 1;
      }

  // 2. requires_state — flag must be set
  flags = spec[PROP_SPEC_REQUIRES_STATE];
  if (flags)
    for (i = 0; i < sizeof(flags); i++)
      if (!st[flags[i]])
      {
        if (spec[PROP_SPEC_MISSING_MSG])
          write(_render_msg(spec[PROP_SPEC_MISSING_MSG], "") + "\n");
        return 1;
      }

  // 3. requires_state_unset — block whenever the flag has a value, even
  // when that value matches the current player. The existing-occupant
  // message is the right feedback for "you cannot sit on a chair you
  // are already sitting on".
  flags = spec[PROP_SPEC_REQUIRES_STATE_UNSET];
  if (flags)
    for (i = 0; i < sizeof(flags); i++)
      if (st[flags[i]])
      {
        // the one holding it may be the player: being told somebody else is
        // there when it is you reads as a bug
        if (st[flags[i]] == this_player()->query_name() &&
            spec[PROP_SPEC_ALREADY_SELF_MSG])
          write(_render_msg(spec[PROP_SPEC_ALREADY_SELF_MSG], "") + "\n");
        else if (spec[PROP_SPEC_ALREADY_SET_MSG])
          write(_render_msg(spec[PROP_SPEC_ALREADY_SET_MSG],
                            "" + st[flags[i]]) + "\n");
        return 1;
      }

  // 4. requires_state_match — every key must match expected value
  if (spec[PROP_SPEC_REQUIRES_STATE_MATCH])
  {
    mapping match;
    string * mkeys;

    match = spec[PROP_SPEC_REQUIRES_STATE_MATCH];
    mkeys = map_indices(match);
    for (i = 0; i < sizeof(mkeys); i++)
    {
      mixed expected;

      expected = match[mkeys[i]];
      if (expected == PROP_VALUE_PLAYER_NAME)
        expected = this_player()->query_name();
      if (st[mkeys[i]] != expected)
      {
        if (spec[PROP_SPEC_MISSING_MATCH_MSG])
          write(_render_msg(spec[PROP_SPEC_MISSING_MATCH_MSG], "") + "\n");
        return 1;
      }
    }
  }

  // 5. set_state — apply mutations
  if (spec[PROP_SPEC_SET_STATE])
  {
    mapping setmap;
    string * skeys;

    setmap = spec[PROP_SPEC_SET_STATE];
    skeys = map_indices(setmap);
    for (i = 0; i < sizeof(skeys); i++)
    {
      mixed v;

      v = setmap[skeys[i]];
      if (v == PROP_VALUE_PLAYER_NAME)
        v = this_player()->query_name();
      st[skeys[i]] = v;
    }
  }

  // 6. clear_state — reset flags
  flags = spec[PROP_SPEC_CLEAR_STATE];
  if (flags)
    for (i = 0; i < sizeof(flags); i++)
      st[flags[i]] = nil;

  // a state that gives light (a lit rune) changes the location's
  _update_light();

  // messages
  if (spec[PROP_SPEC_MSG_ME])
    write(_render_msg(spec[PROP_SPEC_MSG_ME], "") + "\n");
  // read as any written text is read: framed, in its language (the common
  // tongue unless the instance names one), garbled for whoever cannot read it
  if (spec[PROP_SPEC_SHOW_TEXT])
  {
    if (function_exists("read_message", this_player()))
      write(this_player()->read_message(ov[spec[PROP_SPEC_SHOW_TEXT]],
                                        stringp(ov[PROP_OVERRIDE_LANGUAGE]) ?
                                          ov[PROP_OVERRIDE_LANGUAGE] : STD_LANG,
                                        1, DEFAULT_FRAME_STYLE));
    else
      write(ov[spec[PROP_SPEC_SHOW_TEXT]] + "\n");
  }
  if (spec[PROP_SPEC_MSG_OTHERS])
  {
    object loc;
    loc = query_entity();
    if (loc)
      tell_room(loc,
                _render_msg(spec[PROP_SPEC_MSG_OTHERS],
                            this_player()->query_cap_name()) + "\n",
                ({ this_player() }));
  }

  return 1;
}

// ************************************************************
//  Matching helpers
// ************************************************************

// The plural words one instance answers to: its type's plural noun, its own
// plural and the plural of every word it answers to, so "receptacles" names a
// group of instances that only say "receptacle".
private string * _instance_plurals(mapping inst)
{
  string * ids, * ret;
  mapping spec, overrides;
  int i;

  ret = ({ });
  spec = (mapping)handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
  overrides = inst[PROP_FIELD_OVERRIDES];

  if (spec && stringp(spec[PROP_TYPE_NOUN_PLURAL]) &&
      strlen(spec[PROP_TYPE_NOUN_PLURAL]))
    ret += ({ spec[PROP_TYPE_NOUN_PLURAL] });
  if (overrides && stringp(overrides[PROP_OVERRIDE_PLURAL]))
    ret += ({ overrides[PROP_OVERRIDE_PLURAL] });

  ids = (string *)handler("props")->query_id_list(inst[PROP_FIELD_TYPE]);
  if (!ids) ids = ({ });
  if (overrides && pointerp(overrides[PROP_OVERRIDE_IDS]))
    ids += overrides[PROP_OVERRIDE_IDS];
  for (i = 0; i < sizeof(ids); i++)
    if (member_array(pluralize(ids[i]), ret) == -1)
      ret += ({ pluralize(ids[i]) });

  return ret;
}

/*
 * Returns 1 if `str` matches the instance — either against the type's
 * id_list from the registry, or the instance's per-location id.
 */
private int _str_matches_instance(string str, mapping inst)
{
  string * ids;
  mapping spec;
  string material_phrase;
  string mat_id;
  int j;

  if (!str || !strlen(str)) return 0;

  // Per-instance handles (chair_1, silla_hierro, …) are intentionally
  // NOT matched here — they are coder-only. _find_by_handle serves
  // the builder cmd path directly against PROP_FIELD_ID.

  ids = (string *)handler("props")->query_id_list(inst[PROP_FIELD_TYPE]);
  spec = (mapping)handler("props")->query_type_spec(inst[PROP_FIELD_TYPE]);
  if (!ids) ids = ({ });

  // a word this instance adds of its own
  if (inst[PROP_FIELD_OVERRIDES] &&
      pointerp(inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_IDS]) &&
      member_array(str, inst[PROP_FIELD_OVERRIDES][PROP_OVERRIDE_IDS]) != -1)
    return 1;

  // Bare singular id.
  if (member_array(str, ids) != -1) return 1;

  // A plural this instance is named by.
  if (member_array(str, _instance_plurals(inst)) != -1) return 1;

  // Bare plural noun.
  if (spec && spec[PROP_TYPE_NOUN_PLURAL] == str) return 1;

  // Material-composed variants — same language macro that populates
  // query_alias/query_plurals, so the ordering is defined once per
  // language and consumed everywhere consistently.
  material_phrase = "";
  mat_id = _instance_material(inst);
  if (mat_id && strlen(mat_id))
    material_phrase = (string)table("materials")->query_material_phrase(mat_id);

  if (!strlen(material_phrase)) return 0;

  for (j = 0; j < sizeof(ids); j++)
  {
    string id;
    string composed;
    id = ids[j];
    composed = _LANG_PROPS_ID_WITH_MATERIAL;
    if (composed == str) return 1;
  }

  if (spec && spec[PROP_TYPE_NOUN_PLURAL])
  {
    string id;
    string composed;
    id = spec[PROP_TYPE_NOUN_PLURAL];
    composed = _LANG_PROPS_ID_WITH_MATERIAL;
    if (composed == str) return 1;
  }

  return 0;
}

/*
 * Returns every attached instance whose ids include `str`. Handles
 * the mudlib's numeric-disambiguation idiom (`silla 2` -> the 2nd
 * matching silla) by peeling a trailing integer, filtering on the
 * base, then narrowing to the requested slot. Caller decides what
 * to do with cardinality > 1.
 */
/*
 * Peel the words a player puts in front of the thing itself -- "lie ON THE
 * bunk", "tumbarse EN EL camastro". A prop's verbs read naturally with a
 * preposition, and the parser hands the whole tail through as the argument, so
 * the front of it is trimmed until a word is reached that could name something.
 */
private string _strip_filler(string str)
{
  string * filler, * words;
  int i;

  if (!str || !strlen(str))
    return str;

  filler = _LANG_FILLER_WORDS;
  words = explode(str, " ") - ({ "" });

  for (i = 0; i < sizeof(words); i++)
    if (member_array(lower_case(words[i]), filler) < 0)
      break;

  // every word was filler: the player named nothing, so hand back nothing and
  // let the bare-verb auto-target have its turn
  if (i >= sizeof(words))
    return "";

  return implode(words[i ..], " ");
}

private mapping * _find_matching_instances(string str)
{
  mapping * ret;
  string base;
  int num;
  int i;

  ret = ({ });
  str = _strip_filler(str);
  if (!str || !strlen(str)) return ret;

  if (sscanf(str, "%s %d", base, num) != 2 || num <= 0)
  {
    base = str;
    num = 0;
  }

  for (i = 0; i < sizeof(props_instances); i++)
    if (_str_matches_instance(base, props_instances[i]))
      ret += ({ props_instances[i] });

  if (num > 0)
  {
    if (num > sizeof(ret)) return ({ });
    return ({ ret[num - 1] });
  }

  return ret;
}

/*
 * Used by the look hook where ambiguity does not warrant an error —
 * returns the FIRST match (or nil if there are zero matches).
 */
private mapping _find_unique_match(string str)
{
  mapping * matches;
  matches = _find_matching_instances(str);
  return sizeof(matches) ? matches[0] : nil;
}

/*
 * Bare-verb auto-target lookup. For each attached instance whose
 * type recognises `verb`, checks whether the current state would
 * let the action fire — its REQUIRES_STATE flags are truthy and
 * its REQUIRES_STATE_MATCH fields match (resolving
 * PROP_VALUE_PLAYER_NAME against the caller). Covers the natural
 * reverse-verb cases (`stand` while sitting, `extinguish` while
 * the fireplace is lit, `right` while the chair is tipped) without
 * a bespoke rule per type.
 */
private mapping * _auto_target_instances(string verb)
{
  mapping * ret;
  string player_name;
  int i;

  ret = ({ });
  if (!verb || !strlen(verb)) return ret;
  player_name = this_player()->query_name();

  for (i = 0; i < sizeof(props_instances); i++)
  {
    mapping inst;
    string type;
    string canonical;
    mixed * plan;
    mapping spec;
    mapping st;
    string * required;
    mapping match;
    int ok;
    int j;

    mixed raw_canonical;
    mixed raw_plan;

    inst = props_instances[i];
    type = inst[PROP_FIELD_TYPE];
    if (!type || !strlen(type)) continue;

    raw_canonical = handler("props")->query_canonical_action(type, verb);
    if (!stringp(raw_canonical)) continue;
    canonical = raw_canonical;

    raw_plan = handler("props")->query_action_plan(type, canonical);
    if (!pointerp(raw_plan)) continue;
    plan = raw_plan;
    if (sizeof(plan) < 2 || !mappingp(plan[1])) continue;

    spec = plan[1];
    st = inst[PROP_FIELD_STATE];

    // The instance must satisfy every state precondition — that is
    // exactly the "the player could type <verb> <this prop>" test.
    // Actions without any state precondition (pray on an altar,
    // sit on a chair, smell the bar) are excluded on purpose: they
    // read as intentionally unspecific and shouldn't guess a target.
    required = spec[PROP_SPEC_REQUIRES_STATE];
    match    = spec[PROP_SPEC_REQUIRES_STATE_MATCH];
    if (!required && !match) continue;

    ok = 1;

    if (required)
      for (j = 0; ok && j < sizeof(required); j++)
        if (!st || !st[required[j]])
          ok = 0;

    if (ok && match)
    {
      string * keys;
      keys = map_indices(match);
      for (j = 0; ok && j < sizeof(keys); j++)
      {
        mixed expected;
        expected = match[keys[j]];
        if (expected == PROP_VALUE_PLAYER_NAME)
          expected = player_name;
        if (!st || st[keys[j]] != expected)
          ok = 0;
      }
    }

    if (ok)
      ret += ({ inst });
  }

  return ret;
}

/**
 * Whether any prop here has an action answering to the verb.
 */
private int _verb_known_here(string verb)
{
  int i;

  if (!verb || !strlen(verb)) return 0;

  for (i = 0; i < sizeof(props_instances); i++)
    if (stringp(handler("props")->query_canonical_action(
          props_instances[i][PROP_FIELD_TYPE], verb)))
      return 1;

  return 0;
}

/**
 * The question asked when a verb comes without a target: the verb's own entry
 * in _LANG_PROPS_VERB_PROMPTS, or the generic one built around the verb.
 */
private string _missing_target_message(string verb)
{
  mapping prompts;

  prompts = _LANG_PROPS_VERB_PROMPTS;
  if (prompts[verb])
    return prompts[verb];

  return sprintf(_LANG_PROPS_VERB_PROMPT_DEFAULT, capitalize(verb));
}

// Every instance whose type has an action answering to `verb` that depends on
// the prop's state, whatever that state is now. Actions with no state
// precondition stay out, as in _auto_target_instances.
private mapping * _instances_with_verb(string verb)
{
  mapping * ret;
  int i;

  ret = ({ });
  if (!verb || !strlen(verb)) return ret;

  for (i = 0; i < sizeof(props_instances); i++)
  {
    string type;
    mixed canonical, plan;

    type = props_instances[i][PROP_FIELD_TYPE];
    if (!type || !strlen(type)) continue;

    canonical = handler("props")->query_canonical_action(type, verb);
    if (!stringp(canonical)) continue;

    plan = handler("props")->query_action_plan(type, canonical);
    if (!pointerp(plan) || sizeof(plan) < 2 || !mappingp(plan[1])) continue;

    if (plan[1][PROP_SPEC_REQUIRES_STATE] ||
        plan[1][PROP_SPEC_REQUIRES_STATE_MATCH])
      ret += ({ props_instances[i] });
  }

  return ret;
}

/**
 * Whether the verb belongs, on some prop here, to an action left to a skill
 * this_player() knows (PROP_SPEC_YIELDS_TO_SKILL).
 */
private int _yields_to_skill(string verb)
{
  object me;
  int i;

  me = this_player();
  if (!me || !verb || !strlen(verb)) return 0;

  for (i = 0; i < sizeof(props_instances); i++)
  {
    string type;
    mixed canonical, plan;

    type = props_instances[i][PROP_FIELD_TYPE];
    if (!type || !strlen(type)) continue;

    canonical = handler("props")->query_canonical_action(type, verb);
    if (!stringp(canonical)) continue;

    plan = handler("props")->query_action_plan(type, canonical);
    if (!pointerp(plan) || sizeof(plan) < 2 || !mappingp(plan[1])) continue;

    if (stringp(plan[1][PROP_SPEC_YIELDS_TO_SKILL]) &&
        me->query_known_skill(plan[1][PROP_SPEC_YIELDS_TO_SKILL]))
      return 1;
  }

  return 0;
}

/*
 * For builder-cmd lookups: find an instance by its per-location id
 * first, falling back to the first instance of that type. Returns
 * nil if neither matches.
 */
private mapping _find_by_handle(string handle)
{
  int i;

  if (!handle || !strlen(handle)) return nil;

  for (i = 0; i < sizeof(props_instances); i++)
    if (props_instances[i][PROP_FIELD_ID] == handle)
      return props_instances[i];

  for (i = 0; i < sizeof(props_instances); i++)
    if (props_instances[i][PROP_FIELD_TYPE] == handle)
      return props_instances[i];

  return nil;
}

// ************************************************************
//  Stats
// ************************************************************

mixed * stats()
{
  return component::stats() +
         ({ ({ "Prop instances", props_instances, }) });
}
