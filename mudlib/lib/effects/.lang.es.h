
// effects / base_effect — cadenas visibles para el jugador (español)

// etiquetas de rol de combate, indexadas por las constantes de combat.h

// --- combat_fixes: mensajes de protección ---
#define _LANG_EFFECT_PROTECT_YOU_PRE "Proteges a "
#define _LANG_EFFECT_PROTECT_YOU_POST " del ataque.\n"
#define _LANG_EFFECT_PROTECT_VICTIM " valientemente te protege.\n"
#define _LANG_EFFECT_PROTECT_DOER " salta delante de tu víctima, interceptando tu hechizo y recibiéndolo en su cuerpo!\n"
#define _LANG_EFFECT_PROTECT_ROOM_1 " valientemente protege a "
#define _LANG_EFFECT_PROTECT_ROOM_2 " del hechizo de "
#define _LANG_EFFECT_PROTECT_ROOM_3 ".\n"

// --- environment_fixes ---
#define _LANG_EFFECT_ENV_NO_EFFECT "¡Tu hechizo no es efectivo!\n"
#define _LANG_EFFECT_ENV_WEAKER "Tu hechizo parece no funcionar tan bien como es normal en él.\n"
#define _LANG_EFFECT_ENV_STRONGER "Tu hechizo parece funcionar mejor de lo que es habitual en él.\n"

// --- guild_fixes ---
#define _LANG_EFFECT_PUNISH_ALIGN "Notas como tu Dios mira en tu corazón y no encuentra lo que debiera.\n" + \
    "Sientes como pierdes algo por esta humillación.\n"

// --- base_effect: mensajes de bloqueo ---
#define _LANG_EFFECT_NOT_APPROVED "Este efecto no es para mortales ya que aún no está aprobado.\n"
#define _LANG_EFFECT_OWN_AURA_BLOCKS "Tu propia aura protectora te impide hacer eso.\n"
#define _LANG_EFFECT_CANT_WHILE_HIDDEN "No puedes hacer eso estando escondido.\n"
#define _LANG_EFFECT_PROTECTED_TARGET_PRE "Algún tipo de protección te impide hacer eso sobre "
#define _LANG_EFFECT_PROTECTED_TARGET_POST ".\n"
#define _LANG_EFFECT_CANT_ON_PRE "No puedes hacer eso sobre "
#define _LANG_EFFECT_CANT_ON_POST ".\n"
// efectos de varios objetivos: un nombre que no está, más nombres de los que
// admite el efecto, un objetivo que se ha ido
#define _LANG_EFFECT_MANY_MISSING_PRE "No ves a '"
#define _LANG_EFFECT_MANY_MISSING_POST "' por aquí.\n"
#define _LANG_EFFECT_MANY_GONE_PRE "Tu objetivo "
#define _LANG_EFFECT_MANY_GONE_POST " está demasiado lejos.\n"
#define _LANG_EFFECT_ROLE_BLOCKS "Tu rol de combate actual no te permite realizar eso.\n"
#define _LANG_EFFECT_COMPONENTS_MISSING_PRE "Para formular este hechizo necesitas llevar contigo: "
#define _LANG_EFFECT_COMPONENTS_MISSING_POST ".\n"
#define _LANG_EFFECT_COMPONENTS_LOST "Después de tanto trabajo te falta el componente esencial del hechizo, y toda su energía se pierde.\n"
#define _LANG_EFFECT_COMPONENTS_LOST_ROOM " sufre una desconcentración de última hora y pierde el hechizo.\n"

// --- base_effect: mensajes de comienzo ---
#define _LANG_EFFECT_START_SPELL_PRE "Comienzas a formular el hechizo '"
#define _LANG_EFFECT_START_SPELL_POST "'.\n"
#define _LANG_EFFECT_START_SPELL_ROOM " comienza a formular un hechizo.\n"
#define _LANG_EFFECT_START_SKILL_PRE " Comienzas a ejecutar la habilidad '"
#define _LANG_EFFECT_START_SKILL_POST "'.\n"

// --- base_effect: help() ---
#define _LANG_EFFECT_CATEGORY_NONE "ninguna"
#define _LANG_EFFECT_HELP_NAME "Nombre: "
#define _LANG_EFFECT_HELP_LEVEL "Nivel: "
#define _LANG_EFFECT_HELP_CATEGORY "Categoría: "
#define _LANG_EFFECT_HELP_REACH "Alcance: "
// reach ids (see <living/effects.h>) -> name: where the target must be at the start
#define _LANG_EFFECT_REACH_NAMES ([ \
  "self": "personal", \
  "touch": "de toque", \
  "single": "individual", \
  "ranged": "a distancia", \
  "area": "de área", \
  "wide": "de área extensa" \
])
// how far a target that moves away is still followed
#define _LANG_EFFECT_HELP_FOLLOW "\nSi huye: "
#define _LANG_EFFECT_FOLLOW_NONE "no le sigue"
#define _LANG_EFFECT_FOLLOW_ONE "le sigue a 1 sala"
#define _LANG_EFFECT_FOLLOW_PRE "le sigue hasta "
#define _LANG_EFFECT_FOLLOW_POST " salas"
#define _LANG_EFFECT_HELP_COST "Coste: "
#define _LANG_EFFECT_HELP_ROLE_NEEDED "\nActitud de combate requerida: "
#define _LANG_EFFECT_HELP_DESC "\nDescripción:\n"
#define _LANG_EFFECT_HELP_SEE_ALSO "Ver también: " + implode(help_see_also, ", ") + ".\n"

// --- base_effect: mensajes iguales para todos los efectos. Los que llevan un
// nombre se expanden donde caster/target están en scope en la llamada. ---
#define MSG_NO_TARGET   "No parece haber nadie aquí con ese nombre.\n"
#define MSG_NO_ITEM     "No ves nada así por aquí.\n"
#define MSG_WHICH_ITEM   "¿" + capitalize(verb) + " qué?\n"
#define MSG_WHICH_TARGET "¿" + capitalize(verb) + " a quién?\n"
#define MSG_DISSAPPEAR  "Tu objetivo ha desaparecido.\n"
#define MSG_NO_GPS      "Estás demasiado cansado para hacer eso.\n"
#define MSG_NOT_TAUGHT  "Ni tu gremio ni tu oficio actuales te permiten usar eso: no podrás hasta que estés en uno que sí lo permita.\n"
#define MSG_NO_COMBAT   "No puedes hacer eso en mitad de un combate.\n"
#define MSG_ONLY_COMBAT "Eso sólo tiene sentido en mitad de un combate.\n"
#define MSG_ALREADY_AFFECTED    target->query_cap_name()+" ya está afectado por ese efecto.\n"
#define MSG_NO_SELF     "No puedes hacer eso sobre ti mismo.\n"
#define MSG_WRONG_ENV   "No puedes hacer eso en un lugar como este.\n"
#define MSG_NO_BLIND    "Estando cegado no puedes hacer eso.\n"
#define MSG_SUICIDE_CASTER      "¿¡No querrás suicidarte!?\n"
#define MSG_SUICIDE_ROOM      caster->query_cap_name()+" deja de hacer lo que estaba haciendo.\n"
#define MSG_CANNOT_NOW    "No puedes hacer eso en este momento.\n"
#define MSG_CANNOT_NOW_ROOM  caster->query_cap_name()+" deja de hacer lo que estaba haciendo.\n"
#define MSG_NOSKILL     "Ahora mismo no puedes concentrarte en eso.\n"
#define MSG_NOSKILL_HERE "Aquí no puedes hacer eso.\n"
#define MSG_NO_CONCENTRATION "No consigues concentrarte adecuadamente después del daño recibido.\n"
#define MSG_NO_CAST_HERE "Los hechizos no pueden formularse en este lugar.\n"
#define MSG_MUTE        "Intentas pronunciar las palabras, pero no te sale la voz.\n"
#define MSG_TRANCE      "Estás sumido en un trance: no puedes lanzar hechizos.\n"
#define MSG_PASSED_OUT  "Estás inconsciente y no puedes hacer nada.\n"
// the effect's name, and the seconds left of its lockout
#define MSG_LOCKED(name, seconds) ("Todavía no puedes volver a usar " + name + ": " + \
          ((seconds) < 60 ? "te faltan unos segundos" : \
          (((seconds) + 30) / 60 == 1 ? "te falta un minuto" : \
          "te faltan unos " + (((seconds) + 30) / 60) + " minutos")) + ".\n")
#define MSG_NO_ITEMS    "No puedes hacer eso sobre objetos inanimados.\n"
#define MSG_ON_ITEMS    "Eso sólo puede hacerse sobre objetos inanimados.\n"
#define MSG_NO_CONTINUE "No puedes continuar con lo que estabas haciendo.\n"
#define MSG_NO_MOVE     "Al moverte pierdes la concentración.\n"
#define MSG_NO_RANGE    "Tu objetivo está demasiado lejos.\n"
#define MSG_NO_ON_MOUNT "No puedes hacer eso sobre alguien que vaya montado.\n"
#define MSG_NO_RIDING   "No puedes hacer eso mientras vayas montando.\n"
#define MSG_BUSY     "Estás ocupado haciendo otra cosa.\n"
#define MSG_ERROR       "Este efecto tiene un error, avisa rápidamente a algún programador.\n"
// Ids de categoría de habilidad (de <living/skills.h>) a su nombre visible.
#define _LANG_SKILL_CATEGORIES ([ \
    "combat"    : "combate", \
    "movement"  : "movimiento", \
    "stealth"   : "sigilo", \
    "gathering" : "recolección", \
    "crafting"  : "fabricación", \
    "faith"     : "fe", \
    "mind"      : "mente", \
  ])

// "<item> de <who>": how an item held by someone is named
#define _LANG_EFFECT_ITEM_OF "de"
