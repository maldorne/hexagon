
// common

#define _LANG_CMD_NOTHING_HERE "No hay nada con el nombre '"+arg+"' aquí.\n"
#define _LANG_CMD_DEAD "Estás en forma espiritual, no necesitas conocer eso.\n"

// calendar.c

#define _LANG_CMD_CALENDAR_ALIAS       ({ "calendario" })
#define _LANG_CMD_CALENDAR_SYNTAX      "calendario [años]"
#define _LANG_CMD_CALENDAR_HELP        "Muestra el calendario del mes actual. Con el argumento " + \
                                       "'años' lista los nombres de los años transcurridos."
#define _LANG_CMD_CALENDAR_ARG_YEARS   ({ "años", "anyos", "years" })
#define _LANG_CMD_CALENDAR_ERA_HEADER  "Calendario de la presente era:\n\n"
#define _LANG_CMD_CALENDAR_TITLE       "Calendario"
#define _LANG_CMD_CALENDAR_USAGE       "Sintaxis: calendario [años]\n"
#define _LANG_CMD_CALENDAR_WEEK_HEADER "  L   M   X   J   V   S   D\n"

// kill.c

#define _LANG_CMD_KILL_ALIAS ({ "matar", "atacar" })
#define _LANG_CMD_KILL_SYNTAX "atacar <objetivos>"
#define _LANG_CMD_KILL_HELP "Comienza a atacar a los objetivos especificados."
#define _LANG_CMD_KILL_NOT_ALLOWED "No está permitido.\n"
#define _LANG_CMD_KILL_NOT_ALLOWED_ARRAY ({ "todo", "todos", "all", "everyone", "*" })
#define _LANG_CMD_KILL_NO_NEED_WHEN_DEAD "Tu estado etéreo tiene poco efecto en el mundo material.\n"
#define _LANG_CMD_KILL_NOT_FOUND "No consigues encontrar a "+me->expand_nickname(str)+".\n"
#define _LANG_CMD_KILL_NOT_SUICIDE "¿Te quieres suicidar?\n"
#define _LANG_CMD_KILL_NOT_ALIVE "Intentas golpear a " + str + ", pero " + str + " no " + \
                                 "parece darse cuenta.\n"
#define _LANG_CMD_KILL_START "Ok. Comienzas a pelear con " + query_multiple_short(res, 0) + ".\n"
#define _LANG_CMD_KILL_NO_FIGHT "No puedes atacar a nadie en este lugar.\n"

// look.c

#define _LANG_CMD_LOOK_ALIAS ({ "mirar" })
#define _LANG_CMD_LOOK_SYNTAX "mirar [a] [<objeto>]"
#define _LANG_CMD_LOOK_HELP "Devuelve la descripción de un objeto o (por defecto) " + \
                    "la localización en la que te encuentras."
#define _LANG_CMD_LOOK_NO_ENVIRONMENT "No estás en ningún sitio... no puedes ver nada.\n"
#define _LANG_CMD_LOOK_BLINDED "No puedes ver nada. ¡Estás cegado!\n"

// speak (set the language you speak / write). `name` is the language's
// real-world display name; `str` the raw input the player typed.
#define _LANG_CMD_SPEAK_ALIAS ({ "hablar" })
#define _LANG_CMD_SPEAK_SYNTAX "hablar [<idioma>]"
#define _LANG_CMD_SPEAK_HELP "Elige el idioma en el que hablas y escribes. Sin " + \
                    "argumentos muestra tu idioma actual y los que conoces."
#define _LANG_CMD_SPEAK_SELECT "Debes seleccionar un idioma para hablar.\n"
#define _LANG_CMD_SPEAK_CURRENT "Ahora hablas en " + name + ".\n"
#define _LANG_CMD_SPEAK_KNOWN_HEADER "Puedes hablar en los siguientes idiomas:\n"
#define _LANG_CMD_SPEAK_NONE "No conoces ningún idioma.\n"
#define _LANG_CMD_SPEAK_UNKNOWN "No conoces el idioma '" + str + "'.\n"
#define _LANG_CMD_SPEAK_NOW_USING "Usando el idioma " + name + " para hablar y escribir.\n"

// glance

#define _LANG_CMD_GLANCE_ALIAS ({ "ojear" })
#define _LANG_CMD_GLANCE_SYNTAX "ojear [<objeto>]"
#define _LANG_CMD_GLANCE_HELP "Devuelve una descripción corta de un objeto o del lugar donde estás."
#define _LANG_CMD_LOOK_TOO_DARK "Está demasiado oscuro como para ver algo.\n"
#define _LANG_CMD_LOOK_TOO_BRIGHT "Estás deslumbrado por la luz.\n"
#define _LANG_CMD_GLANCE_YOURSELF ", ¡Eres tú mismo!\n"

// prompt

#define _LANG_CMD_PROMPT_ALIAS ({ "prompt" })
#define _LANG_PROMPT_CLEAN "borrar"
#define _LANG_PROMPT_CURRENT "Tu prompt actual es: '" + user->query_prompt_string() + "'\n"
#define _LANG_PROMPT_SYNTAX "prompt <texto>"
#define _LANG_PROMPT_HELP "Cambia o elimina el prompt usado actualmente.\n" + \
           "Puedes cambiarlo usando 'prompt <texto>', o quitarlo con 'prompt " + \
           _LANG_PROMPT_CLEAN + "'.\n" + \
           "En <texto>, se aceptan los siguientes atajos:\n" + \
           "     $n -> tu nombre\n" + \
           "     $h -> tus puntos de vida actuales\n" + \
           "     $g -> tus puntos de energía actuales\n" + \
           "     $B -> comenzar negrita\n" + \
           "     $m -> el nombre del mud\n" + \
           ((user && user->query_coder()) ? "     $~ -> path actual\n" : "") + \
           "\nPor ejemplo: 'prompt $n ($h)' mostrará en cada línea:\n" + \
           "     " + (me ? me->query_name() : "$n") + \
           " (" + (me ? "" + me->query_hp() : "$h") + ") >\n"
#define _LANG_PROMPT_OK "Ok, prompt cambiado.\n"

// whoami

#define _LANG_CMD_WHOAMI_ALIAS ({ "whoami", "yo", "quiensoy" })
#define _LANG_CMD_WHOAMI_SYNTAX "whoami"
#define _LANG_CMD_WHOAMI_HELP "Muestra información sobre tu propio personaje."
#define _LANG_WHOAMI_CLASS_FIRST "   Clase:\n"
#define _LANG_WHOAMI_CLASS_EACH "     " + (me->query_class_ob())->query_short() + \
      " de nivel " + me->query_level() + ".\n"
#define _LANG_WHOAMI_GUILD_FIRST "   Gremios:\n"
#define _LANG_WHOAMI_GUILD_EACH "     " + capitalize(g_names[i]->query_short()) + \
      " de nivel " + guilds[g_names[i]][0] + ".\n";
#define _LANG_WHOAMI_JOB_FIRST "   Oficios:\n"
#define _LANG_WHOAMI_JOB_EACH "     " + capitalize(j_names[i]->query_short()) + \
      " de nivel " + jobs[j_names[i]][0] + ".\n";

// commands

#define _LANG_CMD_COMMANDS_ALIAS ({ "comandos" })
#define _LANG_CMD_COMMANDS_SYNTAX "comandos [-l]"
#define _LANG_CMD_COMMANDS_HELP "Muestra todos los comandos que tienes disponibles.\n" + \
                                "comandos -l para una lista con más información."
#define _LANG_CMD_COMMANDS_CATEGORY_MSG "\n%^GREEN%^Comandos de " + categories[i] + ":%^RESET%^\n"

// retire

#define _LANG_CMD_RETIRE_ALIAS ({ "retirar" })
#define _LANG_CMD_RETIRE_SYNTAX "retirar"
#define _LANG_CMD_RETIRE_HELP "Borra todos los datos y elimina tu personaje."
#define _LANG_CMD_RETIRE_GUEST "Eres un invitado en " + mud_name() + ".\n" + \
        "¿Aún no tienes un personaje y ya estás pensando en retirarte?\n"

// score

#define _LANG_CMD_SCORE_ALIAS ({ "puntos", "score" })
#define _LANG_CMD_SCORE_SYNTAX "puntos [-d]"
#define _LANG_CMD_SCORE_HELP "Muestra algunos datos sencillos sobre tu personaje.\n" + \
        "Usa -d para una información algo más detallada."
#define _LANG_CMD_SCORE_AGE "Tienes " + seconds_to_time_string(age) + " de edad.\n";

// configuration

#define _LANG_CMD_CONFIG_ALIAS ({ "configuracion", "configuración", "config", "settings" })
#define _LANG_CMD_CONFIG_SYNTAX "configuración [<categoría> [<tema> [<valor>]]]"
#define _LANG_CMD_CONFIG_HELP "Muestra y cambia de un solo sitio lo que puedes ajustar de tu cuenta y de tu personaje."
#define _LANG_CMD_CONFIG_NOT_VALID_CATEGORY "'" + words[0] + "' no es una categoría de la configuración.\n"
#define _LANG_CMD_CONFIG_NOT_VALID_TOPIC "'" + words[1] + "' no es algo que se configure en " + title + ".\n"
#define _LANG_CMD_CONFIG_NOT_VALID_VALUE "'" + value + "' no vale para " + title + " / " + topic + ". "
#define _LANG_CMD_CONFIG_CANNOT_SET "Eso no se puede cambiar ahora mismo.\n"
#define _LANG_CMD_CONFIG_REFUSED title + " / " + topic + ": no se puede cambiar ahora mismo.\n"
#define _LANG_CMD_CONFIG_OPTIONS_IN_CATEGORY "  %^BOLD%^" + title + "%^RESET%^ " + owner + ":\n"
#define _LANG_CMD_CONFIG_OWNER_USER "(de tu cuenta, igual en todos tus personajes)"
#define _LANG_CMD_CONFIG_OWNER_PLAYER "(de este personaje)"
#define _LANG_CMD_CONFIG_FOR_USER "Configuración de " + me->query_cap_name()
#define _LANG_CMD_CONFIG_CURRENT title + " / " + topic + ": [ " + shown + " ]\n"
#define _LANG_CMD_CONFIG_ADJUSTED title + " / " + topic + ": [ " + shown + " ] (se ha ajustado lo que pediste)\n"
#define _LANG_CMD_CONFIG_ACCEPTS_BOOL "Acepta sí o no.\n"
#define _LANG_CMD_CONFIG_ACCEPTS_INT "Acepta un número entre " + setting[CONFIG_MIN] + " y " + setting[CONFIG_MAX] + ".\n"
#define _LANG_CMD_CONFIG_ACCEPTS_CHOICE "Acepta: " + implode(setting[CONFIG_OPTIONS], ", ") + ".\n"
#define _LANG_CMD_CONFIG_ACCEPTS_STRING "Acepta cualquier texto, o 'nada' para dejarlo vacío.\n"
#define _LANG_CMD_CONFIG_USE_COMMANDS "  Entre corchetes, el comando que hace lo mismo y tiene su propia ayuda.\n"
#define _LANG_CMD_CONFIG_HINT "  'configuración <categoría> <tema>' dice qué valores acepta cada cosa,\n" + \
  "  y 'configuración <categoría> <tema> <valor>' la cambia.\n"

// sheet

#define _LANG_CMD_SHEET_ALIAS ({ "ficha" })
#define _LANG_CMD_SHEET_SYNTAX "ficha"
#define _LANG_CMD_SHEET_HELP "Muestra datos extendidos sobre tu personaje."

#define _LANG_CMD_SHEET_NAME "Nombre"
#define _LANG_CMD_SHEET_CANNOT_FIND "Lo siento, no encuentro a '"+name+"'.\n"
#define _LANG_CMD_SHEET_BASIC_CHARACTERISTICS "Características básicas"
#define _LANG_CMD_SHEET_CAN_ALSO_USE "También puedes usar: 'habilidades', " + \
        "'maestrías' y 'estilos'.\n"
#define _LANG_STATS_INTOX "Intoxicación"

// verbose

#define _LANG_CMD_VERBOSE_ALIAS ({ "detalle", "verbose" })
#define _LANG_CMD_VERBOSE_SYNTAX "detalle <sí|no>"
#define _LANG_CMD_VERBOSE_HELP "Configura descripciones más largas por defecto."
#define _LANG_CMD_VERBOSE_ON "Ok, estás en modo detallado.\n"
#define _LANG_CMD_VERBOSE_OFF "Ok, estás en modo abreviado.\n"
#define _LANG_CMD_VERBOSE_CURRENT_ON "Estás en modo detallado.\n"
#define _LANG_CMD_VERBOSE_CURRENT_OFF "Estás en modo abreviado.\n"

// inform

#define _LANG_CMD_INFORM_ALIAS ({ "informar", "información", "informacion", "inform" })
#define _LANG_CMD_INFORM_SYNTAX "informar [evento <sí|no>]"
#define _LANG_CMD_INFORM_HELP "Muestra los ajustes de información automática sobre eventos."
#define _LANG_INFORM_HEADER "Estado de los eventos de información:\n"
#define _LANG_INFORM_BLOCKED "Todos los eventos están siendo reprimidos.\n" + \
      "Utiliza 'informar sí' para desbloquearlos.\n"
#define _LANG_INFORM_EVENTS_UNBLOCKED "Bloqueo de los eventos eliminado.\n"
#define _LANG_INFORM_EVENTS_BLOCKED "Bloqueo de todos los eventos añadido.\n"
#define _LANG_INFORM_ALL_ON "Todos los eventos activados.\n"
#define _LANG_INFORM_ALL_OFF "Todos los eventos desactivados.\n"
#define _LANG_INFORM_UNKNOWN_EVENT "Tipo de evento desconocido.\n"
#define _LANG_INFORM_ON "Eventos de tipo '" + frog[0] + "' activados.\n"
#define _LANG_INFORM_OFF "Eventos de tipo '" + frog[0] + "' desactivados.\n"

// bury

#define _LANG_CMD_BURY_ALIAS ({ "enterrar" })
#define _LANG_CMD_BURY_SYNTAX "enterrar"
#define _LANG_CMD_BURY_HELP "Elimina todos los cuerpos en tu localización. Nada de los cuerpos enterrados podrá ser recuperado."
#define _LANG_CMD_BURY_DEAD "Tú, un espíritu, ¿quieres enterrar cadáveres?\n"
#define _LANG_CMD_BURY_WATER "¿Quieres enterrar algo estando en el agua?\n"
#define _LANG_CMD_BURY_MSG "Entierras " + (counter == 1 ? "el cuerpo" : "los cuerpos") + " bajo tierra.\n"
#define _LANG_CMD_BURY_NO "¡No has encontrado ningún cuerpo!\n"

// cost

#define _LANG_CMD_COST_ALIAS ({ "coste" })
#define _LANG_CMD_COST_SYNTAX "coste"
#define _LANG_CMD_COST_HELP "Muestra tu experiencia actual y cuánto te falta para subir de nivel."
#define _LANG_CMD_COST_INTRO "Avanzarás tu nivel de:\n"
#define _LANG_CMD_COST_CLASS "   - Clase  con: %^BOLD%^" + ob->query_next_level_xp(me) + "%^RESET%^ puntos (llevas "+me->query_xp()+").\n"
#define _LANG_CMD_COST_GUILD "   - Gremio con: %^BOLD%^" + ob->query_next_level_xp(me) + "%^RESET%^ puntos (llevas "+me->query_xp()+").\n"

// stop

#define _LANG_CMD_STOP_ALIAS ({ "detener", "stop" })
#define _LANG_CMD_STOP_SYNTAX "detener <combates | seguimiento>"
#define _LANG_CMD_STOP_HELP "Detiene tus combates pendientes, o deja de seguir a quien sigues."
#define _LANG_CMD_STOP_NOT_FIGHTING "No estás luchando con nadie.\n"
#define _LANG_CMD_STOP_MSG "Has dejado de luchar con " + query_multiple_short(obs)+".\n"
#define _LANG_CMD_STOP_FOLLOW_OPTIONS ({ "seguimiento", "seguimientos", "seguir", "persecuciones", "persecución", "persecucion" })
#define _LANG_CMD_STOP_NOT_FOLLOWING "No estás siguiendo a nadie en estos momentos.\n"
#define _LANG_CMD_STOP_FIGHT_OPTIONS ({ "combates", "peleas" })
#define _LANG_CMD_STOP_FIGHTS_OK "Ok. Deteniendo combates, tardará un poco...\n"
#define _LANG_CMD_STOP_ALREADY_STOPPING "Ya estás intentando detener los combates, espera un poco.\n"

// encumbrance

#define _LANG_CMD_ENCUMBRANCE_ALIAS ({ "carga" })
#define _LANG_CMD_ENCUMBRANCE_SYNTAX "carga"
#define _LANG_CMD_ENCUMBRANCE_HELP "Muestra tu carga actual y máxima."
#define _LANG_CMD_ENCUMBRANCE_MSG "Tu inventario actual pesa "+now+" y puedes cargar como mucho "+max+", gracias a tu fuerza.\n"

// wimpy

#define _LANG_CMD_WIMPY_ALIAS ({ "cobardía", "cobardia" })
#define _LANG_CMD_WIMPY_SYNTAX "cobardía <num>"
#define _LANG_CMD_WIMPY_HELP "Establece el porcentaje de vida al que tienes que llegar para que tu personaje intente huir."
#define _LANG_CMD_WIMPY_NO_NUMBER "Debes introducir un numero.\n"
#define _LANG_CMD_WIMPY_NO_VALID "Debes introducir un numero entre 0 y 100. Actualmente seleccionado a ( "+me->query_wimpy()+" % )."+"\n"
#define _LANG_CMD_WIMPY_BRAVE "Ok. Estás en modo valiente.\n"
#define _LANG_CMD_WIMPY_MSG "Ok. Tu valentía te hará no huir hasta que no bajes de un "+wimpy+"% de tus puntos de vida.\n"

// money

#define _LANG_CMD_MONEY_ALIAS ({ "dinero" })
#define _LANG_CMD_MONEY_SYNTAX "dinero"
#define _LANG_CMD_MONEY_HELP "Muestra la cantidad de dinero que llevas encima y que tienes en los bancos."
#define _LANG_CMD_MONEY_ON_YOU "Llevas encima monedas por valor de:\n   " + MONEY_HAND->money_value_string(value) + "\n\n"
#define _LANG_CMD_MONEY_ON_BANK "En ["+bank->query_short()+"] tienes almacenado:\n   "
#define _LANG_CMD_MONEY_ON_BANK_EMPTY "En ["+bank->query_short()+"] tienes una cuenta abierta sin fondos.\n"
#define _LANG_CMD_MONEY_TOTAL "\nEn total, tienes acumulado:\n   "+MONEY_HAND->money_value_string(total) + ".\n"
#define _LANG_CMD_MONEY_ON_YOU_EMPTY "No llevas dinero encima.\n"

// condition

#define _LANG_CMD_CONDITION_ALIAS ({ "estado" })
#define _LANG_CMD_CONDITION_SYNTAX "estado [<nombre> | todo]"
#define _LANG_CMD_CONDITION_HELP "Muestra el estado de salud de un personaje o de todos los personajes en la localización."
#define _LANG_CMD_CONDITION_OPTIONS "Sintaxis: 'estado' para comprobar tu estado de salud, o\n" + \
                                    "          'estado <nombre>' para ver el estado de otro, o\n" + \
                                    "          'estado todo' para comprobar a todos los de tu entorno.\n"
#define _LANG_CMD_CONDITION_IS_DEAD "Está muert"+obs[i]->query_vowel()+"."
#define _LANG_CMD_CONDITION_HEADER "Estado en que se encuentran:\n"

// combats

#define _LANG_CMD_COMBATS_ALIAS ({ "combates" })
#define _LANG_CMD_COMBATS_SYNTAX "combates"
#define _LANG_CMD_COMBATS_HELP "Muestra a los personajes con los que estás luchando."
#define _LANG_CMD_COMBATS_NOBODY "No estás luchando con nadie.\n"
#define _LANG_CMD_COMBATS_MSG "Estás luchando con " + query_multiple_short(obs)+".\n"

// past

#define _LANG_CMD_PAST_ALIAS ({ "pasado", "past" })
#define _LANG_CMD_PAST_SYNTAX "pasado"
#define _LANG_CMD_PAST_HELP "Muestra el historial de lo que otros personajes te han dicho."

// inventory

#define _LANG_CMD_INVENTORY_ALIAS ({ "inventario" })
#define _LANG_CMD_INVENTORY_SYNTAX "inventario"
#define _LANG_CMD_INVENTORY_HELP "Muestra el inventario de tu personaje."

// away

#define _LANG_CMD_AWAY_ALIAS ({ "ausente", "ausencia", "away" })
#define _LANG_CMD_AWAY_SYNTAX "ausencia [mensaje]"
#define _LANG_CMD_AWAY_HELP "Establece un mensaje de ausencia para que los demás jugadores lo vean cuando te hablen."
#define _LANG_CMD_AWAY_NONE "No has indicado ningún mensaje de ausencia.\n"
#define _LANG_CMD_AWAY_REMOVED "Mensaje de ausencia borrado.\n"
#define _LANG_CMD_AWAY_OK "Mensaje de ausencia establecido a: %^BOLD%^RED%^'" + str + "'%^RESET%^.\n"

// consider

#define _LANG_CMD_CONSIDER_ALIAS ({ "considerar" })
#define _LANG_CMD_CONSIDER_SYNTAX "considerar <nombre>"
#define _LANG_CMD_CONSIDER_HELP "Muestra la diferencia de nivel entre tu personaje y el de otro."
#define _LANG_CMD_CONSIDER_EXIST "Necesitas considerar algo que exista.\n"
#define _LANG_CMD_CONSIDER_CODER "Atacar a un programador no es recomendable.\n"
#define _LANG_CMD_CONSIDER_15 "¡Ni se te ocurra atacar a "+obs[i]->query_cap_name()+", podría acabar contigo sólo con mirarte!\n"
#define _LANG_CMD_CONSIDER_10 "¡Estás loco si quieres atacar a "+obs[i]->query_cap_name()+"!\n"
#define _LANG_CMD_CONSIDER_M10 "¡Podrías matar a "+obs[i]->query_cap_name()+" con un soplido!\n"
#define _LANG_CMD_CONSIDER_NOT_THAT "No puedes considerar eso.\n"
#define _LANG_CMD_CONSIDER_14 ({ + \
          " es demasiado débil para molestarse en atacar.\n", + \
          " es mucho más débil que tú.\n", + \
          " es bastante más débil que tú.\n", + \
          " es más débil que tú.\n", + \
          " es un poco más débil que tú.\n", + \
          " es aproximadamente igual que tú.\n", + \
          " es un poco más fuerte que tú.\n", + \
          " es más fuerte que tú.\n", + \
          " es bastante más fuerte que tú.\n", + \
          " es mucho más fuerte que tú.\n", + \
          " es "+(obs[i]->query_article())+" más fuerte de la región.\n" })
#define _LANG_CMD_CONSIDER_NOT_14 ({ + \
          " es demasiado débil para molestarse en atacar.\n", + \
          " es más débil que tú.\n", + \
          " es aproximadamente igual que tú.\n", + \
          " es más fuerte que tú.\n", + \
          " es "+(obs[i]->query_article())+" más fuerte de la región.\n" })

// travel

#define _LANG_CMD_TRAVEL_ALIAS ({ "viajar" })
#define _LANG_CMD_TRAVEL_SYNTAX "viajar [<dirección>]"
#define _LANG_CMD_TRAVEL_HELP "Tu montura sigue el camino en esa dirección por sí sola, paso a paso: donde el camino gira toma la salida más cercana, y donde se bifurca se detiene.\nVuelve a escribir el comando, sin dirección, para detenerte. Una pelea, una puerta cerrada o cualquier cosa que cierre el paso también te detiene.\nNecesita que estés sobre una montura o vehículo, llevándolo tú."
#define _LANG_CMD_TRAVEL_NO_MOUNT "Sólo funciona si estás sobre una montura o vehículo.\n"
#define _LANG_CMD_TRAVEL_WHERE "¿"+capitalize(verb)+" hacia dónde?\n"

// equipment

#define _LANG_CMD_EQUIPMENT_ALIAS ({ "equipo" })
#define _LANG_CMD_EQUIPMENT_SYNTAX "equipo [todo]"
#define _LANG_CMD_EQUIPMENT_HELP "Muestra el estado de tu equipo."
#define _LANG_CMD_EQUIPMENT_HEADER "Estado de tu equipo:\n"
#define _LANG_CMD_EQUIPMENT_WEAP "  Armas:\n"
#define _LANG_CMD_EQUIPMENT_SHIE "  Escudos:\n"
#define _LANG_CMD_EQUIPMENT_ARMO "  Armaduras:\n"
#define _LANG_CMD_EQUIPMENT_NOTHING "  No llevas nada puesto ni estás sosteniendo nada.\n"
#define _LANG_CMD_EQUIPMENT_FOOTER "Utiliza 'equipo todo' para ver el estado de todo lo que estás cargando.\n"

// pov

#define _LANG_CMD_POV_ALIAS ({ "pov" })
#define _LANG_CMD_POV_SYNTAX "pov < "+implode( POV_TYPES, " | ")+" >"
#define _LANG_CMD_POV_HELP "Cambia la forma en que se perciben el resto de personajes del entorno."
#define _LANG_CMD_POV_CURRENT "Tu apuntador actual es: "
#define _LANG_CMD_POV_MSG "Ok, tipo de apuntador cambiado a '" + str + "'.\n"

// time

#define _LANG_CMD_TIME_ALIAS ({ "time", "hora", "fecha" })
#define _LANG_CMD_TIME_SYNTAX "time"
#define _LANG_CMD_TIME_REAL  "Mundo real:  "
#define _LANG_CMD_TIME_GAME  "En el juego: "
#define _LANG_CMD_TIME_HELP  "Muestra la hora y la fecha del mundo real y las del juego en el que estás."

// grope 

#define _LANG_CMD_GROPE_ALIAS ({ "palpar" })
#define _LANG_CMD_GROPE_SYNTAX "palpar"
#define _LANG_CMD_GROPE_HELP "Para buscar alguna salida a tu alrededor cuando no puedas ver."
#define _LANG_CMD_GROPE_NO_DARK "Palpar los alrededores únicamente te servirá cuando estés ciego o esté muy oscuro.\n"
#define _LANG_CMD_GROPE_LOCKOUT "Debes esperar un rato antes de volver a palpar de nuevo.\n"
#define _LANG_CMD_GROPE_NOTHING "Buscas a tu alrededor pero no encuentras nada.\n"
#define _LANG_CMD_GROPE_PLAYER_ME "¡Te encuentras a " + contents[j]->query_cap_name()+"!\n"
#define _LANG_CMD_GROPE_PLAYER_THEM "¡"+me->query_cap_name()+" choca contigo.\n"
#define _LANG_CMD_GROPE_PLAYER_ROOM "¡"+me->query_cap_name()+" choca con "+contents[j]->query_cap_name()+".\n"
#define _LANG_CMD_GROPE_NPC_ME "¡Parece que te has chocado con "+contents[j]->query_cap_name()+"!\n"
#define _LANG_CMD_GROPE_NPC_ROOM "¡"+me->query_cap_name()+" se choca con "+contents[j]->query_cap_name()+"!\n"
#define _LANG_CMD_GROPE_DOOR_ME "Palpas a tu alrededor y encuentras una puerta hacia "+contents[j]->query_dest()+".\n"
#define _LANG_CMD_GROPE_DOOR_ROOM me->query_cap_name()+" se golpea contra la puerta hacia "+contents[j]->query_dest()+".\n"
#define _LANG_CMD_GROPE_OTHER_ME "Te golpeas contra "+contents[j]->query_cap_name()+".\n"
#define _LANG_CMD_GROPE_OTHER_ROOM me->query_cap_name()+" se golpea contra "+contents[j]->query_cap_name()+".\n"
#define _LANG_CMD_GROPE_MSG "Palpas a tu alrededor y encuentras una salida hacia " + dir + ".\n"

// map

#define _LANG_CMD_MAP_ALIAS ({ "mapa" })
#define _LANG_CMD_MAP_SYNTAX "mapa [compacto | unicode | coordenadas]"
#define _LANG_CMD_MAP_HELP "Muestra un mapa de tu entorno."
#define _LANG_CMD_MAP_NO_ENV "¡Sin entorno no puedes hacer eso!\n"
#define _LANG_CMD_MAP_INVALID "Por alguna razón el mapa no funciona en un lugar como este.\n"
#define _LANG_CMD_MAP_INVISIBLE "No puedes consultar el mapa estando completamente invisible.\n"
#define _LANG_CMD_MAP_JUST_ARRIVED "Acabas de llegar y todavía no reconoces el terreno, espera un momento.\n"
#define _LANG_CMD_MAP_LEGEND "Leyenda"
#define _LANG_CMD_MAP_YOUR_POS "Tu posición"
#define _LANG_CMD_MAP_ENEMIES "Enemigos"
#define _LANG_CMD_MAP_FRIENDS "Compañeros de grupos"
#define _LANG_CMD_MAP_GUARDS "Guardias"
#define _LANG_CMD_MAP_DOORS "Puertas"
#define _LANG_CMD_MAP_HOMES "Viviendas"
#define _LANG_CMD_MAP_GUILD "Gremio"
#define _LANG_CMD_MAP_JOB "Oficio"
#define _LANG_CMD_MAP_TEMPLE "Templo"
#define _LANG_CMD_MAP_CHEST "Baúl"
#define _LANG_CMD_MAP_SHOP "Tienda"
#define _LANG_CMD_MAP_PUB "Taberna"
#define _LANG_CMD_MAP_POST "Correos"
#define _LANG_CMD_MAP_LIBRARY "Biblioteca"
#define _LANG_CMD_MAP_SMITHY "Herrería"
#define _LANG_CMD_MAP_STABLES "Establos"
#define _LANG_CMD_MAP_JAIL "Cárcel"
#define _LANG_CMD_MAP_UP_STAIRS "Escaleras de subida"
#define _LANG_CMD_MAP_DOWN_STAIRS "Escaleras de bajada"
#define _LANG_CMD_MAP_NEW_QUESTS "Nuevas misiones"
#define _LANG_CMD_MAP_FINISHED_QUESTS "Misiones terminadas"
#define _LANG_CMD_MAP_COAST "Orilla"
#define _LANG_CMD_MAP_WATER "Agua (se cruza nadando)"
#define _LANG_CMD_MAP_BRIDGE "Puente (con agua debajo)"

#define _LANG_CMD_MAP_OPT_COMPACT ({ "compacto", "compact" })
#define _LANG_CMD_MAP_OPT_UNICODE ({ "unicode" })
#define _LANG_CMD_MAP_OPT_COORDS  ({ "coordenadas", "coords" })

#define _LANG_CMD_MAP_VARIANTS_HELP \
        "\nVariantes:\n" + \
        "  mapa              el mapa estándar, coloreado por área.\n" + \
        "  mapa compacto     una vista densa de un carácter por lugar.\n" + \
        "  mapa unicode      la misma densidad que compacto pero con\n" + \
        "                    glifos reales de dibujo de cajas (necesita\n" + \
        "                    un cliente UTF-8).\n"
#define _LANG_CMD_MAP_VARIANTS_HELP_CODER \
        "  mapa coordenadas  superposición de coordenadas (sólo coders).\n"

#define _LANG_CMD_MAP_UNKNOWN_VARIANT "Variante de mapa desconocida.\n"

// worldmap.c

#define _LANG_CMD_WORLDMAP_ALIAS   ({ "mapamundi", "worldmap" })
#define _LANG_CMD_WORLDMAP_SYNTAX  "mapamundi"
#define _LANG_CMD_WORLDMAP_HELP    "Muestra un mapa a vista de pájaro centrado en el sector en el que estás. " + \
                                   "Cada glifo representa un sector de 10x10; tu posición está marcada con '@'."
#define _LANG_CMD_WORLDMAP_HELP_CODER "Programadores: puedes indicar el tamaño en sectores, mapamundi <ancho> [alto] (3-80 de ancho, 3-40 de alto)."
#define _LANG_CMD_WORLDMAP_USAGE   "Sintaxis: mapamundi [ancho [alto]]\n"
#define _LANG_CMD_WORLDMAP_RANGE   "Las dimensiones deben estar entre 3 y 80 de ancho, 3 y 40 de alto.\n"
#define _LANG_CMD_WORLDMAP_CODER   "No puedes cambiar el tamaño del mapa.\n"
#define _LANG_CMD_WORLDMAP_NOMAP   "Aquí no puedes usar eso.\n"
#define _LANG_CMD_WORLDMAP_LEGEND      "Leyenda"
#define _LANG_CMD_WORLDMAP_YOUR_POS    "Tu posición"
#define _LANG_CMD_WORLDMAP_CITY        "Ciudad o pueblo"
#define _LANG_CMD_WORLDMAP_FOREST      "Bosque"
#define _LANG_CMD_WORLDMAP_FOREST_CITY "Ciudad en el bosque"
#define _LANG_CMD_WORLDMAP_PLAINS      "Llanura"
#define _LANG_CMD_WORLDMAP_TUNDRA      "Tundra"
#define _LANG_CMD_WORLDMAP_SWAMP       "Pantano"
#define _LANG_CMD_WORLDMAP_DESERT      "Desierto"
#define _LANG_CMD_WORLDMAP_HILLS       "Colinas"
#define _LANG_CMD_WORLDMAP_MOUNTAIN    "Montañas"
#define _LANG_CMD_WORLDMAP_VOLCANO     "Volcán"
#define _LANG_CMD_WORLDMAP_TAIGA       "Taiga"
#define _LANG_CMD_WORLDMAP_RUINS       "Ruinas"
#define _LANG_CMD_WORLDMAP_FARM        "Tierras de cultivo"
#define _LANG_CMD_WORLDMAP_MINE        "Mina"
#define _LANG_CMD_WORLDMAP_RIVER       "Río"
#define _LANG_CMD_WORLDMAP_LAKE        "Lago"
#define _LANG_CMD_WORLDMAP_COAST       "Costa"
#define _LANG_CMD_WORLDMAP_BEACH       "Playa"
#define _LANG_CMD_WORLDMAP_MARSH       "Marisma"
#define _LANG_CMD_WORLDMAP_UNDERGROUND "Subterráneo"

// idle.c
#define _LANG_IDLE_ALIAS ({ "inactivo", "idle" })
#define _LANG_IDLE_SYNTAX "inactivo [<minutos>]"
#define _LANG_IDLE_HELP "Cuántos minutos se mantiene tu personaje en el mundo cuando dejas de\n" + \
                        "estar activo. El mismo valor cubre dos situaciones:\n" + \
                        "  - Si tu conexión sigue viva pero no envías nada durante este tiempo,\n" + \
                        "    se cierra tu sesión y se guarda tu progreso.\n" + \
                        "  - Si tu conexión se cae, tu personaje permanece en el mundo este\n" + \
                        "    tiempo para que puedas reconectarte y continuar donde lo dejaste.\n" + \
                        "    Pasado ese plazo tu personaje sale del mundo y en el próximo login\n" + \
                        "    empezarás de nuevo desde tu último estado guardado.\n" + \
                        "El combate no puede evitarse desconectándose porque tu personaje\n" + \
                        "permanece en el mundo durante ese tiempo.\n" + \
                        "`inactivo` sin argumentos muestra el valor actual y el rango permitido.\n" + \
                        "`inactivo <minutos>` fija un nuevo valor; cualquier valor fuera del rango se ajusta a los límites.\n" + \
                        "También responde a `idle`."
#define _LANG_IDLE_SHOW "La espera de idle es %d minutos (rango permitido %d – %d).\n"
#define _LANG_IDLE_SET "Espera de idle ajustada a %d minutos.\n"

// read. `str` is what the player named, and `ob` the thing being read
#define _LANG_CMD_READ_ALIAS ({ "leer" })
#define _LANG_CMD_READ_SYNTAX "leer <objeto>"
#define _LANG_CMD_READ_HELP "Lee lo que esté escrito en algo: un cartel, una placa, " + \
                            "un libro, una carta. Se nombra la cosa, y se lee lo que pone en ella.\n" + \
                            "\n" + \
                            "Cada texto está escrito en un idioma. Si no lo conoces, verás las letras " + \
                            "revueltas, y sabrás al menos en qué idioma está; usa 'hablar' para ver " + \
                            "cuáles sabes.\n" + \
                            "\n" + \
                            "Leer no es lo mismo que mirar: 'mirar <objeto>' te dice cómo es la cosa, " + \
                            "'leer <objeto>' te da lo que pone en ella.\n" + \
                            "\n" + \
                            "Un pergamino se lee en voz alta, nombrando su objetivo si el hechizo lo " + \
                            "tiene: 'leer <pergamino> sobre <objetivo>'. Solo quien conoce la magia de " + \
                            "su hechizo puede descifrar la escritura."
#define _LANG_CMD_READ_WHAT "¿Leer el qué?\n"
#define _LANG_CMD_READ_CANNOT_FIND "No ves ningún '" + str + "' por aquí.\n"
#define _LANG_CMD_READ_NOTHING_WRITTEN capitalize(what) + " no tiene nada escrito.\n"
// the word that names the target of a scroll read aloud
#define _LANG_CMD_READ_SCROLL_ON ({ "sobre", "on" })

// group. `name` is the party's name, `who` the one being talked about, and
// `str` what the player typed
#define _LANG_CMD_GROUP_ALIAS ({ "grupo" })
#define _LANG_CMD_GROUP_SYNTAX "grupo <orden> [<nombre>]"
#define _LANG_CMD_GROUP_HELP "Un grupo reúne a varios jugadores para algo que quieren hacer juntos. " + \
    "Tiene un canal propio, se ve en el mapa quién va contigo, y dura lo que queráis: " + \
    "no se guarda de una partida a otra.\n" + \
    "\n" + \
    "Quien lo crea lo dirige, y es el único que puede invitar, expulsar, cambiarle el " + \
    "nombre o cederlo. Si se marcha, el grupo pasa a manos del siguiente. Para crear " + \
    "uno hace falta llevar unas horas de juego, aunque a cualquiera pueden invitarle.\n" + \
    "\n" + \
    "  grupo crear [<nombre>]     lo crea, contigo al frente.\n" + \
    "  grupo invitar <jugador>    le ofrece unirse; tiene un rato para aceptar.\n" + \
    "  grupo unirse               acepta la invitación que te hayan hecho.\n" + \
    "  grupo lista                quiénes sois.\n" + \
    "  grupo estado               cómo está de salud cada uno.\n" + \
    "  grupo canal <mensaje>      habla por el canal del grupo.\n" + \
    "  grupo despedirse           te sales.\n" + \
    "  grupo nombre <nombre>      le cambia el nombre.\n" + \
    "  grupo expulsar <jugador>   lo saca del grupo.\n" + \
    "  grupo lider <jugador>      le cedes el mando.\n" + \
    "  grupo finalizar            lo deshace.\n" + \
    "\n" + \
    "El canal del grupo también responde a 'aventurero <mensaje>'. Para que no te " + \
    "inviten a ninguno, mira 'consentir'."

#define _LANG_CMD_GROUP_CREATE ({ "crear" })
#define _LANG_CMD_GROUP_END ({ "finalizar" })
#define _LANG_CMD_GROUP_LEAVE ({ "despedirse" })
#define _LANG_CMD_GROUP_LIST ({ "lista" })
#define _LANG_CMD_GROUP_STATUS ({ "estado" })
#define _LANG_CMD_GROUP_NAME ({ "nombre" })
#define _LANG_CMD_GROUP_INVITE ({ "invitar" })
#define _LANG_CMD_GROUP_JOIN ({ "unirse" })
#define _LANG_CMD_GROUP_KICK ({ "expulsar" })
#define _LANG_CMD_GROUP_LEADER ({ "lider", "líder" })
#define _LANG_CMD_GROUP_CHANNEL ({ "canal" })

#define _LANG_CMD_GROUP_DEFAULT_NAME "Grupo de " + me->query_cap_name()
#define _LANG_CMD_GROUP_UNKNOWN_OPTION "No sé qué es eso. Mira 'ayuda grupo'.\n"
#define _LANG_CMD_GROUP_IN_PARTY "Perteneces al grupo '" + name + "'.\n"
#define _LANG_CMD_GROUP_NOT_IN_PARTY "Para eso tienes que pertenecer a un grupo.\n"
#define _LANG_CMD_GROUP_ALREADY_IN_PARTY "Ya perteneces a un grupo.\n"
#define _LANG_CMD_GROUP_NOT_LEADER "Sólo quien dirige el grupo puede hacer eso.\n"
#define _LANG_CMD_GROUP_TOO_YOUNG "Tu personaje es aún demasiado joven para dirigir un grupo.\n"
#define _LANG_CMD_GROUP_NAME_TOO_LONG "Ese nombre es demasiado largo.\n"
#define _LANG_CMD_GROUP_NEEDS_NAME "Tienes que decir un nombre.\n"
#define _LANG_CMD_GROUP_NEEDS_PLAYER "Tienes que decir a quién.\n"

#define _LANG_CMD_GROUP_CREATED_ME "Creas el grupo '" + name + "'.\n"
#define _LANG_CMD_GROUP_CREATED_ROOM me->query_cap_name() + " crea el grupo '" + name + "'.\n"
#define _LANG_CMD_GROUP_ENDED_ME "Das por terminado el grupo.\n"
#define _LANG_CMD_GROUP_ENDED_THEM me->query_cap_name() + " da por terminado el grupo.\n"
#define _LANG_CMD_GROUP_LEFT_ME "Te despides del grupo.\n"
#define _LANG_CMD_GROUP_LEFT_THEM me->query_cap_name() + " se despide del grupo.\n"
#define _LANG_CMD_GROUP_DISSOLVED "Al quedarte solo, el grupo se disuelve.\n"
#define _LANG_CMD_GROUP_LEADER_CANNOT_LEAVE "Diriges el grupo: cédelo a otro o dalo por terminado.\n"

#define _LANG_CMD_GROUP_LIST_HEADER "Grupo '" + name + "':\n"
#define _LANG_CMD_GROUP_LIST_LEADER " (al mando)"
#define _LANG_CMD_GROUP_RENAMED_ME "El grupo pasa a llamarse '" + name + "'.\n"
#define _LANG_CMD_GROUP_RENAMED_THEM me->query_cap_name() + " le cambia el nombre al grupo: '" + name + "'.\n"

#define _LANG_CMD_GROUP_NO_SUCH_PLAYER "No hay nadie conectado con ese nombre.\n"
#define _LANG_CMD_GROUP_NOT_YOURSELF "A ti mismo no.\n"
#define _LANG_CMD_GROUP_THEY_HAVE_PARTY who->query_cap_name() + " ya pertenece a un grupo.\n"
#define _LANG_CMD_GROUP_THEY_REFUSE who->query_cap_name() + " no quiere que le inviten a grupos.\n"
#define _LANG_CMD_GROUP_THEY_BLOCK who->query_cap_name() + " no quiere aceptar tus invitaciones.\n"
#define _LANG_CMD_GROUP_FULL "El grupo está completo.\n"
#define _LANG_CMD_GROUP_INVITED_ME "Invitas a " + who->query_cap_name() + " a tu grupo.\n"
#define _LANG_CMD_GROUP_INVITED_THEM me->query_cap_name() + " te invita al grupo '" + name + "'.\n" + \
    "Escribe 'grupo unirse' si quieres entrar; la invitación no dura mucho.\n"

#define _LANG_CMD_GROUP_NOT_INVITED "No te ha invitado nadie a ningún grupo.\n"
#define _LANG_CMD_GROUP_INVITE_GONE "Ese grupo ya no existe.\n"
#define _LANG_CMD_GROUP_JOINED_ME "Te unes al grupo '" + name + "'.\n"
#define _LANG_CMD_GROUP_JOINED_THEM me->query_cap_name() + " se une al grupo.\n"

#define _LANG_CMD_GROUP_NOT_A_MEMBER "En tu grupo no hay nadie con ese nombre.\n"
#define _LANG_CMD_GROUP_KICKED_ME "Expulsas a " + who->query_cap_name() + " del grupo.\n"
#define _LANG_CMD_GROUP_KICKED_THEM me->query_cap_name() + " te expulsa del grupo.\n"
#define _LANG_CMD_GROUP_KICKED_OTHERS me->query_cap_name() + " expulsa del grupo a " + who->query_cap_name() + ".\n"

#define _LANG_CMD_GROUP_ALREADY_LEADER "Ya diriges tú el grupo.\n"
#define _LANG_CMD_GROUP_HANDED_ME "Cedes el mando del grupo a " + who->query_cap_name() + ".\n"
#define _LANG_CMD_GROUP_HANDED_THEM me->query_cap_name() + " te cede el mando del grupo.\n"
#define _LANG_CMD_GROUP_HANDED_OTHERS me->query_cap_name() + " cede el mando del grupo a " + who->query_cap_name() + ".\n"

// description

#define _LANG_CMD_DESCRIPTION_ALIAS ({ "descripcion", "descripción" })
#define _LANG_CMD_DESCRIPTION_SYNTAX "descripción [<texto> | escribir | borrar]"
#define _LANG_CMD_DESCRIPTION_HELP "Escribe lo que ven los demás cuando te miran."
#define _LANG_CMD_DESCRIPTION_CLEAR ({ "borrar" })
#define _LANG_CMD_DESCRIPTION_EDIT ({ "escribir" })
#define _LANG_CMD_DESCRIPTION_CURRENT "Cuando te miran, ven:\n\n   " + me->query_description() + \
  "\n\n'descripción borrar' vuelve a la de por defecto.\n"
#define _LANG_CMD_DESCRIPTION_DEFAULT "No has escrito ninguna descripción, así que al mirarte " + \
  "se ve la de por defecto.\nEscribe 'descripción <texto>', o 'descripción escribir' para " + \
  "usar tu editor.\n"
#define _LANG_CMD_DESCRIPTION_SET "Ahora, cuando te miran, ven lo que has escrito.\n"
#define _LANG_CMD_DESCRIPTION_CLEARED "Vuelves a tener la descripción por defecto.\n"
#define _LANG_CMD_DESCRIPTION_UNCHANGED "Tu descripción no cambia.\n"
#define _LANG_CMD_DESCRIPTION_TOO_LONG "Es demasiado larga: como mucho " + \
  me->query_max_description_length() + " caracteres.\n"

// title

#define _LANG_CMD_TITLE_ALIASES ({ "titulo", "título", "titulos", "títulos", "title", "titles" })
#define _LANG_CMD_TITLE_SYNTAX "titulo\n" + \
                               "          titulo <número>\n" + \
                               "          titulo ninguno"
#define _LANG_CMD_TITLE_HELP "Lista los títulos que has conseguido y escoge cuál luces."
#define _LANG_CMD_TITLE_NO_TITLE ({ "ninguno", "nada", "none" })
#define _LANG_CMD_TITLE_NONE_EARNED "Todavía no has conseguido ningún título.\n"
#define _LANG_CMD_TITLE_HEADER "Tus títulos:\n\n"
#define _LANG_CMD_TITLE_LINE "  %2d) %-40s (%s)%s\n"
#define _LANG_CMD_TITLE_FROM_CLASS "clase"
#define _LANG_CMD_TITLE_FROM_GUILD "gremio"
#define _LANG_CMD_TITLE_FROM_JOB "oficio"
#define _LANG_CMD_TITLE_FROM_DEED "hazaña"
#define _LANG_CMD_TITLE_FROM_RACE_GROUP "rango"
#define _LANG_CMD_TITLE_WORN "  [ actual ]"
#define _LANG_CMD_TITLE_FOOTER "\nEscribe 'titulo <número>' para lucirlo, " + \
                               "o 'titulo ninguno' para no lucir ninguno.\n"
#define _LANG_CMD_TITLE_CLEARED "Ya no luces ningún título.\n"
#define _LANG_CMD_TITLE_NOT_YOURS "No tienes ningún título con ese número.\n"
#define _LANG_CMD_TITLE_SET "Ahora luces el título '" + me->query_title() + "'.\n"

// quests

#define _LANG_CMD_QUESTS_ALIAS ({ "misiones", "mision", "misión" })
#define _LANG_CMD_QUESTS_SYNTAX "misiones [terminadas|info|aceptar|entregar|abandonar] [<número>]"
#define _LANG_CMD_QUESTS_HELP "Muestra lo que te ofrecen quienes están contigo y las " + \
      "misiones que llevas entre manos, con un número para cada una.\n" + \
      "  misiones                ofertas de aquí y misiones tuyas, numeradas\n" + \
      "  misiones terminadas     las que ya has entregado, por cadenas\n" + \
      "  misiones terminadas <n> todo el detalle de la terminada n\n" + \
      "  misiones info <n>       todo el detalle de la número n\n" + \
      "  misiones aceptar <n>    aceptas una de las que te ofrecen\n" + \
      "  misiones entregar <n>   entregas una de las tuyas a quien la espera aquí\n" + \
      "  misiones abandonar <n>  dejas una de las tuyas, y pierdes lo avanzado\n" + \
      "Los números son los del listado de ese momento: 'misiones terminadas' " + \
      "lleva su propia cuenta, y los demás valen para todo lo demás. " + \
      "Para aceptar o entregar, si sólo hay una que encaje, el número sobra."

#define _LANG_CMD_QUESTS_TITLE "Misiones"
#define _LANG_CMD_QUESTS_NONE "No llevas ninguna misión entre manos.\n"
#define _LANG_CMD_QUESTS_OFFERS_FROM name + " te ofrece:\n"
#define _LANG_CMD_QUESTS_OFFERS_HERE "Aquí se ofrece:\n"
#define _LANG_CMD_QUESTS_YOURS "Tus misiones:\n"
#define _LANG_CMD_QUESTS_ENTRY "  [%^BOLD%^" + index + "%^RESET%^] " + quest->query_title()
#define _LANG_CMD_QUESTS_PROGRESS_ONE " (" + done + " de " + needed + ")"
#define _LANG_CMD_QUESTS_PROGRESS_MANY " (" + met + " de " + total + " objetivos)"
#define _LANG_CMD_QUESTS_FINISHED " (%^BOLD%^RED%^terminada%^RESET%^)"
#define _LANG_CMD_QUESTS_COMPLETE_HERE " [%^BOLD%^YELLOW%^?%^RESET%^] " + \
      "entrégasela a " + name

#define _LANG_CMD_QUESTS_NEW_OFFERS name + \
      " tiene nuevas misiones para ti.\n"

#define _LANG_CMD_QUESTS_COMPLETE_IN_PLACE " [%^BOLD%^YELLOW%^?%^RESET%^] " + \
      "aquí puedes entregarla"
#define _LANG_CMD_QUESTS_COMPLETE_ALONE " [%^BOLD%^YELLOW%^?%^RESET%^] " + \
      "puedes entregarla tú mismo, donde estés"

#define _LANG_CMD_QUESTS_HINT_LEAD "Escribe "
#define _LANG_CMD_QUESTS_ANY_NUMBER "<número>"
#define _LANG_CMD_QUESTS_HINT_INFO "'misiones info " + which + "' para ver más de una"
#define _LANG_CMD_QUESTS_HINT_ACCEPT "'misiones aceptar " + which + "' para aceptarla"
#define _LANG_CMD_QUESTS_HINT_COMPLETE "'misiones entregar " + which + "' para entregarla"
#define _LANG_CMD_QUESTS_HINT_ABANDON "'misiones abandonar " + which + "' para dejarla"
#define _LANG_CMD_QUESTS_HINT_DONE_INFO "'misiones terminadas " + which + "' para ver una"

#define _LANG_CMD_QUESTS_OBJECTIVE_LINE "- " + objectives[j][OBJ_TEXT] + " (" + \
      progress[j] + " de " + objectives[j][OBJ_COUNT] + ")\n"

#define _LANG_CMD_QUESTS_NO_SUCH "No hay ninguna misión con ese número.\n"
#define _LANG_CMD_QUESTS_NOT_AN_OFFER "Esa no es una de las que te ofrecen aquí.\n"
#define _LANG_CMD_QUESTS_NOT_YOURS "Esa no es una de tus misiones.\n"
#define _LANG_CMD_QUESTS_CANNOT_COMPLETE "Esa misión no se puede entregar aquí.\n"
#define _LANG_CMD_QUESTS_WHICH "¿Cuál? Dilo con su número.\n"

#define _LANG_CMD_QUESTS_CHAIN_INTRO "Esta misión es parte de la cadena:\n\n"
#define _LANG_CMD_QUESTS_CHAIN_STEPS_INTRO "Esta cadena está compuesta de las misiones:\n\n"
#define _LANG_CMD_QUESTS_CHAIN_TITLE "%^BOLD%^" + chain_title + "%^RESET%^\n"
#define _LANG_CMD_QUESTS_CHAIN_STEP "  " + (j + 1) + ". " + \
      step_quest->query_title() + mark + "\n"
#define _LANG_CMD_QUESTS_STEP_DONE " %^BOLD%^YELLOW%^✓%^RESET%^"

#define _LANG_CMD_QUESTS_DONE_HEADER "Misiones terminadas"
#define _LANG_CMD_QUESTS_DONE_NONE "No has entregado ninguna misión todavía.\n"
#define _LANG_CMD_QUESTS_DONE_ENTRY "  [%^BOLD%^" + index + "%^RESET%^] " + \
      quest->query_title() + \
      (done[id][QUEST_TIMES] > 1 ? " (" + done[id][QUEST_TIMES] + " veces)" : "") + \
      ", " + ctime(done[id][QUEST_LAST], 4) + "\n"
#define _LANG_CMD_QUESTS_DONE_OPTIONS ({ "terminadas", "hechas" })

#define _LANG_CMD_QUESTS_INFO_OPTIONS ({ "info" })
#define _LANG_CMD_QUESTS_ACCEPT_OPTIONS ({ "aceptar" })
#define _LANG_CMD_QUESTS_COMPLETE_OPTIONS ({ "entregar" })
#define _LANG_CMD_QUESTS_ABANDON_OPTIONS ({ "abandonar", "dejar" })

// crafts

#define _LANG_CMD_CRAFTS_ALIAS ({ "encargos", "encargo" })
#define _LANG_CMD_CRAFTS_SYNTAX "encargos [info|encargar] [<número>] [<objeto>]"
#define _LANG_CMD_CRAFTS_HELP "Muestra lo que hacen por encargo los artesanos que " + \
      "están contigo, con un número para cada cosa.\n" + \
      "  encargos                lo que se puede encargar aquí, numerado\n" + \
      "  encargos info <n>       qué es, qué materiales pide y cuánto cuesta\n" + \
      "  encargos encargar <n>   entregas los materiales, pagas y te lo hacen\n" + \
      "  encargos encargar <n> <objeto>   si es una mejora, sobre ese objeto\n" + \
      "Si sólo hay una cosa que encargar, el número sobra."
#define _LANG_CMD_CRAFTS_INFO_WORDS ({ "info" })
#define _LANG_CMD_CRAFTS_ORDER_WORDS ({ "encargar", "pedir" })
#define _LANG_CMD_CRAFTS_NONE "Aquí nadie te hace trabajos por encargo.\n"
#define _LANG_CMD_CRAFTS_FROM list[i][0]->query_cap_name() + " te puede hacer:\n"
#define _LANG_CMD_CRAFTS_FROM_MATERIALS " (con " + materials_text(list[i][2]["materials"]) + ")"
#define _LANG_CMD_CRAFTS_LIST_FOOTER "Escribe 'encargos info <número>' para ver qué pide cada cosa.\n"
#define _LANG_CMD_CRAFTS_NO_SUCH "No hay ningún encargo con ese número.\n"
#define _LANG_CMD_CRAFTS_FREE "nada"
#define _LANG_CMD_CRAFTS_NEEDS "Materiales: "
#define _LANG_CMD_CRAFTS_COSTS "Precio: "
#define _LANG_CMD_CRAFTS_YOU_LACK "Te falta: "
#define _LANG_CMD_CRAFTS_CANNOT_PAY "No llevas suficiente dinero para pagarlo.\n"
#define _LANG_CMD_CRAFTS_FAILED "No ha podido hacerse el encargo.\n"
#define _LANG_CMD_CRAFTS_DONE_ME who->query_cap_name() + " toma lo que le das, se pone a " + \
      "trabajar y al rato te entrega " + made->query_short() + ".\n"
#define _LANG_CMD_CRAFTS_DONE_ROOM who->query_cap_name() + " le entrega a " + \
      me->query_cap_name() + " un trabajo hecho por encargo.\n"
#define _LANG_CMD_CRAFTS_KIND_NAMES ([ "weapon": "un arma", "armour": "una armadura", "shield": "un escudo" ])
#define _LANG_CMD_CRAFTS_OR " o "
#define _LANG_CMD_CRAFTS_UPGRADE_NAME "Encantar " + what + " (+" + level + ")"
#define _LANG_CMD_CRAFTS_UPGRADE_INFO "Mejora un objeto que ya tienes: " + what + ". " + \
      "El objeto queda encantado con +" + level + ", sin cambiar en nada más.\n"
#define _LANG_CMD_CRAFTS_UPGRADE_IN_USE "Debes tenerlo empuñado o puesto.\n"
#define _LANG_CMD_CRAFTS_WHAT "¿Qué objeto quieres entregar? Escribe 'encargos encargar <número> <objeto>'.\n"
#define _LANG_CMD_CRAFTS_DELIVER_WHAT "¿Qué quieres entregar? Escribe 'entregar <objeto>'.\n"
#define _LANG_CMD_CRAFTS_AMBIGUOUS "Aquí hay varios artesanos que podrían encargarse de eso: usa 'encargos encargar <número> <objeto>'.\n"
#define _LANG_CMD_CRAFTS_REFUSALS ([ \
      UPGRADE_DEAD: "Trabajo para los vivos, no para los fantasmas.\n", \
      UPGRADE_FIGHTING: "¡No mientras hay una pelea! Termina eso primero.\n", \
      UPGRADE_NOT_CARRIED: "No llevas ningún objeto con ese nombre.\n", \
      UPGRADE_WRONG_KIND: "Lo siento, pero ese objeto no puedo encantarlo.\n", \
      UPGRADE_NOT_HELD: "Debes tener empuñado el objeto.\n", \
      UPGRADE_NOT_WORN: "Debes tener puesto el objeto.\n", \
      UPGRADE_ALREADY: "No puedo mejorar un objeto mágico.\n" ])
#define _LANG_CMD_CRAFTS_UPGRADE_DONE_ME "Entregas tu " + item->query_short() + " a " + \
      who->query_short() + ". Pasado un tiempo te l" + item->query_vowel() + \
      " devuelve, pero ahora está encantad" + item->query_vowel() + ".\n"
#define _LANG_CMD_CRAFTS_UPGRADE_DONE_ROOM me->query_cap_name() + " paga por mejorar un objeto.\n"

// smell, listen, taste, feel

#define _LANG_CMD_SMELL_ALIAS ({ "oler", "olfatear" })
#define _LANG_CMD_SMELL_SYNTAX "oler [<algo>]"
#define _LANG_CMD_SMELL_HELP "Hueles el sitio en el que estás o algo de lo que hay en él " + \
      "o llevas encima."
#define _LANG_CMD_SMELL_NOTHING_HERE "No notas ningún olor especial.\n"
#define _LANG_CMD_SMELL_NOTHING_IN "No le notas ningún olor especial.\n"

#define _LANG_CMD_LISTEN_ALIAS ({ "escuchar", "oir", "oír" })
#define _LANG_CMD_LISTEN_SYNTAX "escuchar [<algo>]"
#define _LANG_CMD_LISTEN_HELP "Escuchas el sitio en el que estás o algo de lo que hay en " + \
      "él o llevas encima."
#define _LANG_CMD_LISTEN_NOTHING_HERE "No oyes nada especial.\n"
#define _LANG_CMD_LISTEN_NOTHING_IN "No le oyes nada especial.\n"
#define _LANG_CMD_LISTEN_DEAF "No oyes nada: estás sordo.\n"

#define _LANG_CMD_TASTE_ALIAS ({ "saborear", "probar" })
#define _LANG_CMD_TASTE_SYNTAX "saborear [<algo>]"
#define _LANG_CMD_TASTE_HELP "Pruebas el sabor de algo de lo que hay donde estás o " + \
      "llevas encima."
#define _LANG_CMD_TASTE_NOTHING_HERE "No notas ningún sabor especial.\n"
#define _LANG_CMD_TASTE_NOTHING_IN "No le notas ningún sabor especial.\n"

#define _LANG_CMD_FEEL_ALIAS ({ "tocar", "palpar", "sentir" })
#define _LANG_CMD_FEEL_SYNTAX "tocar [<algo>]"
#define _LANG_CMD_FEEL_HELP "Tocas algo de lo que hay donde estás o llevas encima, o " + \
      "notas el tacto del sitio en el que estás."
#define _LANG_CMD_FEEL_NOTHING_HERE "No notas nada especial al tacto.\n"
#define _LANG_CMD_FEEL_NOTHING_IN "No le notas nada especial al tacto.\n"

// ranking
#define _LANG_CMD_RANKING_ALIAS ({ "ranking", "clasificacion" })
#define _LANG_CMD_RANKING_SYNTAX "ranking [todos] [npcs]"
#define _LANG_CMD_RANKING_HELP "Muestra los niveles más altos alcanzados en tu clase, tu gremio y tus oficios: todos los jugadores de cada nivel y uno de los NPCs con nombre propio. Con 'npcs' salen todos los NPCs, y con 'todos' todos los grupos de tu juego; se pueden juntar. Las entradas de personajes que ya no existen se quitan solas."
#define _LANG_RANKING_LEVEL "Nivel"
#define _LANG_RANKING_KIND_CLASS "Clase"
#define _LANG_RANKING_KIND_GUILD "Gremio"
#define _LANG_RANKING_KIND_JOB "Oficio"
#define _LANG_RANKING_BROKEN "Hay algún error con la clasificación.\n"
#define _LANG_RANKING_REMOVE "quitar"
#define _LANG_RANKING_PRUNE "depurar"
#define _LANG_RANKING_PRUNED "Depurada la clasificación: %d entradas quitadas.\n"
#define _LANG_RANKING_ALL ({ "todos", "all" })
#define _LANG_RANKING_NPCS ({ "npcs", "pnjs" })
#define _LANG_RANKING_USAGE "Uso: ranking [todos] [npcs]\n"
#define _LANG_RANKING_NPCS_HINT "De cada nivel salen todos los jugadores y un solo NPC: 'ranking npcs' los muestra todos.\n"
#define _LANG_RANKING_REMOVED "Quitado de la clasificación.\n"
#define _LANG_RANKING_NOT_FOUND "Ese nombre no está en la clasificación.\n"
#define _LANG_RANKING_EMPTY "Todavía no hay nadie en la clasificación de tus grupos.\n"
#define _LANG_RANKING_HEADER "Los niveles más altos de tus grupos:\n\n"
#define _LANG_RANKING_ALL_HEADER "Los niveles más altos de todos los grupos:\n\n"
#define _LANG_RANKING_ALL_EMPTY "Todavía no hay nadie en la clasificación.\n"
#define _LANG_RANKING_CODER_HINTS "Programadores: 'ranking todos' muestra los grupos de todos los juegos, 'ranking quitar <nombre>' quita un nombre de todos, 'ranking depurar' quita las entradas de personajes que ya no existen.\n"

// jump

#define _LANG_CMD_JUMP_ALIAS ({ "saltar" })
#define _LANG_CMD_JUMP_SYNTAX "saltar [al agua]"
#define _LANG_CMD_JUMP_HELP "Desde un puente, saltas al agua que corre por debajo."
#define _LANG_CMD_JUMP_TARGETS ({ "al rio", "al río", "al agua", "rio", "río", "agua" })
#define _LANG_CMD_JUMP_DEAD "Tú, un espíritu, no tienes de dónde saltar.\n"
#define _LANG_CMD_JUMP_NOWHERE "No hay agua a la que saltar desde aquí.\n"
#define _LANG_CMD_JUMP_WHERE "¿Saltar adónde? Desde aquí sólo puedes saltar al agua.\n"

// record

#define _LANG_CMD_RECORD_ALIAS ({ "antecedentes", "record" })
#define _LANG_CMD_RECORD_SYNTAX "antecedentes"
#define _LANG_CMD_RECORD_HELP "Muestra tus antecedentes penales: en cada lugar donde la ley te ha apuntado un delito, cómo te considera (sospechoso, buscado o proscrito), los puntos que acumulas y tus últimos delitos. Los puntos se pierden con el tiempo."
#define _LANG_RECORD_HEADER "Tus antecedentes:\n\n"
#define _LANG_RECORD_CLEAN "No tienes antecedentes.\n"
#define _LANG_RECORD_LINE "%s: %s (%d puntos)\n"
#define _LANG_RECORD_OFFENCE "  %s, %s, contra %s, en %s.\n"
#define _LANG_RECORD_NOBODY "nadie"
#define _LANG_RECORD_NOWHERE "un lugar desconocido"
#define _LANG_RECORD_STATUS_NAMES ({ "limpio", "sospechoso", "buscado", "proscrito" })
#define _LANG_RECORD_OFFENCE_NAMES ({ "robo", "agresión", "asesinato", "allanamiento", "agresión a un guardia" })

// bosses
#define _LANG_CMD_BOSSES_ALIAS ({ "jefes", "bosses" })
#define _LANG_CMD_BOSSES_SYNTAX "jefes [<nombre>]"
#define _LANG_CMD_BOSSES_HELP "Muestra los jefes de tu juego con su nivel, las veces que ha caído cada uno y los jugadores que ha matado. Con un nombre muestra su nombre completo, su descripción y su historial: quién lo derrotó la primera y la última vez, el combate más corto y los últimos grupos que lo vencieron."
#define _LANG_BOSSES_TITLE "Jefes"
#define _LANG_BOSSES_BROKEN "Hay algún error con los jefes.\n"
#define _LANG_BOSSES_PRUNE "depurar"
#define _LANG_BOSSES_PRUNED "Jefes depurados; quitados: %d.\n"
#define _LANG_BOSSES_NONE "Todavía no se conoce ningún jefe en este juego.\n"
#define _LANG_BOSSES_UNKNOWN "No conoces a ningún jefe con ese nombre.\n"
#define _LANG_BOSSES_TIMES(n) ((n) == 1 ? "1 vez" : (n) + " veces")
#define _LANG_BOSSES_PLAYERS(n) ((n) == 1 ? "1 jugador" : (n) + " jugadores")
#define _LANG_BOSSES_COL_NAME "Jefe"
#define _LANG_BOSSES_COL_LEVEL "Nivel"
#define _LANG_BOSSES_COL_DEFEATS "Caídas"
#define _LANG_BOSSES_COL_KILLED "Víctimas"
#define _LANG_BOSSES_LIST_HINT "Escribe 'jefes <nombre>' para ver su historial.\n"
#define _LANG_BOSSES_RECORD_TOTALS "Derrotado %s. Ha matado a %s.\n\n"
#define _LANG_BOSSES_UNDEFEATED "Nadie lo ha derrotado todavía.\n"
#define _LANG_BOSSES_FIRST "Primera derrota: "
#define _LANG_BOSSES_LAST "Última derrota: "
#define _LANG_BOSSES_FASTEST "Combate más corto: "
#define _LANG_BOSSES_RECENT "Últimos grupos:\n"
#define _LANG_BOSSES_NOBODY "nadie"
#define _LANG_BOSSES_DEATH_LINE "%s, golpe final de %s, con %s (%s)"

// docks
#define _LANG_CMD_DOCKS_ALIAS ({ "muelles", "docks" })
#define _LANG_CMD_DOCKS_SYNTAX "muelles"
#define _LANG_CMD_DOCKS_HELP "Lista los muelles del juego, los lugares donde un barco puede atracar, con el sitio al que pertenece cada uno."
#define _LANG_DOCKS_TITLE "Muelles"
#define _LANG_DOCKS_SEARCHING "Consultas las cartas de navegación...\n"
#define _LANG_DOCKS_NONE "No se conoce ningún muelle en este lugar.\n"
#define _LANG_DOCKS_NO_GAME "No estás en ningún lugar con muelles.\n"
#define _LANG_DOCKS_COL_DOCK "Muelle"
#define _LANG_DOCKS_COL_PLACE "Lugar"

// resistances

#define _LANG_CMD_RESISTANCES_ALIAS ({ "resistencias" })
#define _LANG_CMD_RESISTANCES_SYNTAX "resistencias [<alguien>]"
#define _LANG_CMD_RESISTANCES_HELP "Muestra tus resistencias a cada tipo de daño. " + \
  "Un programador puede ver las de cualquiera."
#define _LANG_CMD_RESISTANCES_TITLE "Resistencias de " + who->query_cap_name()
#define _LANG_CMD_RESISTANCES_NOT_FOUND "No encuentras a '" + name + "'.\n"
#define _LANG_CMD_RESISTANCES_INVULNERABLE "Invulnerable a los hechizos"

// mounts

#define _LANG_CMD_MOUNTS_ALIAS ({ "monturas", "mounts" })
#define _LANG_CMD_MOUNTS_SYNTAX "monturas"
#define _LANG_CMD_MOUNTS_HELP "Muestra tus monturas, numeradas, y dónde está cada una; la que tienes fuera va marcada.\nVéase también: invocar, desinvocar."
#define _LANG_CMD_MOUNTS_NONE "No tienes ninguna montura.\n"
#define _LANG_CMD_MOUNTS_HEADER "Tus monturas:\n"
// owned[i]["name"] es el corto de la montura
#define _LANG_CMD_MOUNTS_LINE "  " + (i + 1) + ". " + owned[i]["name"] + ": " + place + marker + ".\n"
#define _LANG_CMD_MOUNTS_NOWHERE "en el establo"
#define _LANG_CMD_MOUNTS_UNKNOWN "en algún lugar"
#define _LANG_CMD_MOUNTS_OUT " (fuera)"

// summon

#define _LANG_CMD_SUMMON_ALIAS ({ "invocar", "summon" })
#define _LANG_CMD_SUMMON_SYNTAX "invocar <montura>"
#define _LANG_CMD_SUMMON_HELP "Llama a una de tus monturas a tu lado, por su nombre o por su número en la lista de 'monturas'.\nSólo una de tus monturas está fuera a la vez: la que lo estaba se guarda. Dónde puede acudir depende de la montura, y no puedes volver a llamar hasta pasados unos minutos.\nVéase también: monturas, desinvocar."
#define _LANG_CMD_SUMMON_DEAD "En tu estado no puedes hacer eso.\n"
#define _LANG_CMD_SUMMON_NONE "No tienes ninguna montura.\n"
#define _LANG_CMD_SUMMON_WHAT "¿Invocar qué montura? Mira la lista de 'monturas'.\n"
#define _LANG_CMD_SUMMON_UNKNOWN "No tienes esa montura. Mira la lista de 'monturas'.\n"
#define _LANG_CMD_SUMMON_AMBIGUOUS "Más de una de tus monturas encaja: usa su número de la lista de 'monturas'.\n"
#define _LANG_CMD_SUMMON_HERE "Esa montura ya está a tu lado.\n"
#define _LANG_CMD_SUMMON_COOLDOWN "Has llamado a una montura hace muy poco: espera unos minutos.\n"
#define _LANG_CMD_SUMMON_FAILED "La montura no acude.\n"

// dismiss

#define _LANG_CMD_DISMISS_ALIAS ({ "desinvocar", "dismiss" })
#define _LANG_CMD_DISMISS_SYNTAX "desinvocar"
#define _LANG_CMD_DISMISS_HELP "Despide a la montura que tienes fuera, esté donde esté. Puedes volver a llamarla, o a otra, con 'invocar'.\nVéase también: monturas, invocar."
#define _LANG_CMD_DISMISS_NONE "No tienes ninguna montura fuera.\n"

// racegroup, sponsor, promote, demote, exile, readmit, admit

#define _LANG_CMD_RACEGROUP_ALIAS ({ "gruporacial", "racegroup" })
#define _LANG_CMD_RACEGROUP_SYNTAX "gruporacial"
#define _LANG_CMD_RACEGROUP_HELP "Muestra el grupo al que perteneces (tu clan, casa o tribu), tu rango en él y los miembros que tienen rango, con los que están aquí.\n" + \
                                 "Mira también: patrocinar, ascender, degradar, desterrar, readmitir, admitir."
#define _LANG_CMD_RACEGROUP_ADMIN_WORDS ({ "set", "free", "points", "list", "show" })
#define _LANG_CMD_RACEGROUP_NONE "No perteneces a ningún grupo.\n"
#define _LANG_CMD_RACEGROUP_YOURS "Perteneces a %s, como %s.\n"
#define _LANG_CMD_RACEGROUP_HOLDERS "Los que tienen rango:\n"
#define _LANG_CMD_RACEGROUP_NO_HOLDERS "Nadie tiene rango en él.\n"
#define _LANG_CMD_RACEGROUP_HOLDER_LINE "  %-20s %s%s\n"
#define _LANG_CMD_RACEGROUP_HERE "  (aquí)"

#define _LANG_CMD_SPONSOR_ALIAS ({ "patrocinar", "sponsor" })
#define _LANG_CMD_SPONSOR_SYNTAX "patrocinar [<nombre> | cancelar <nombre>]"
#define _LANG_CMD_SPONSOR_HELP "Responde por un amigo que todavía no ha elegido grupo, para que pueda tomar el tuyo diga lo que diga la norma de su raza. Los dos tenéis que estar aquí, y solo puedes patrocinar a uno a la vez: uno nuevo sustituye al anterior. Dura treinta días o hasta que tu amigo elige.\n" + \
                               "Sin argumentos muestra por quién respondes.\n"
#define _LANG_CMD_SPONSOR_CANCEL ({ "cancelar", "retirar", "cancel" })
#define _LANG_CMD_SPONSOR_NONE "No respondes por nadie.\n"
#define _LANG_CMD_SPONSOR_CURRENT "Respondes por %s ante %s, hasta el %s.\n"
#define _LANG_CMD_SPONSOR_CANCELLED "Ya no respondes por %s.\n"

#define _LANG_CMD_PROMOTE_ALIAS ({ "ascender", "promote" })
#define _LANG_CMD_PROMOTE_SYNTAX "ascender <nombre> <rango>"
#define _LANG_CMD_PROMOTE_HELP "Da un rango a un miembro de tu grupo, si el tuyo lo permite. El rango más alto no se da: lo ocupa quien dice la norma del grupo.\n"
#define _LANG_CMD_PROMOTE_SYNTAX_ERROR "¿A quién ascender, y a qué rango?\n"
#define _LANG_CMD_PROMOTE_DONE "%s tiene ahora el rango de %s.\n"

#define _LANG_CMD_DEMOTE_ALIAS ({ "degradar", "demote" })
#define _LANG_CMD_DEMOTE_SYNTAX "degradar <nombre>"
#define _LANG_CMD_DEMOTE_HELP "Quita el rango a un miembro de tu grupo.\n"
#define _LANG_CMD_DEMOTE_SYNTAX_ERROR "¿A quién degradar?\n"
#define _LANG_CMD_DEMOTE_DONE "%s pierde su rango.\n"

#define _LANG_CMD_EXILE_ALIAS ({ "desterrar", "exile" })
#define _LANG_CMD_EXILE_SYNTAX "desterrar <nombre> <motivo>"
#define _LANG_CMD_EXILE_HELP "Destierra de tu grupo a un miembro de rango inferior al tuyo. Pasa al grupo de desterrados de su pueblo y el motivo queda escrito.\n"
#define _LANG_CMD_EXILE_SYNTAX_ERROR "¿A quién desterrar, y por qué?\n"
#define _LANG_CMD_EXILE_DONE "%s queda desterrado.\n"

#define _LANG_CMD_READMIT_ALIAS ({ "readmitir", "readmit" })
#define _LANG_CMD_READMIT_SYNTAX "readmitir <nombre>"
#define _LANG_CMD_READMIT_HELP "Acoge de nuevo a alguien que tu grupo desterró, en su rango más bajo.\n"
#define _LANG_CMD_READMIT_SYNTAX_ERROR "¿A quién readmitir?\n"
#define _LANG_CMD_READMIT_DONE "%s es acogido de nuevo.\n"

#define _LANG_CMD_ADMIT_ALIAS ({ "admitir", "admit" })
#define _LANG_CMD_ADMIT_SYNTAX "admitir <nombre> [<grupo>]"
#define _LANG_CMD_ADMIT_HELP "Acoge en tu grupo a alguien desterrado de otro grupo de su pueblo, si tu grupo acoge desterrados.\n"
#define _LANG_CMD_ADMIT_SYNTAX_ERROR "¿A quién admitir?\n"
#define _LANG_CMD_ADMIT_DONE "%s es acogido.\n"
