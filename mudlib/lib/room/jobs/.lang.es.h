// job entrances and job rooms. `me` is the player joining or leaving, `held`
// the job of the same kind they already hold, `job`
// the job object

#define _LANG_JOB_ENTRANCE_CMDS_JOIN ({ "alistarse", "alistar", "alistarme" })
#define _LANG_JOB_ENTRANCE_CMDS_LEAVE ({ "renunciar" })
#define _LANG_JOB_ENTRANCE_YES ({ "s", "si", "sí" })

#define _LANG_JOB_ENTRANCE_SIGN_LONG "Un cartel cuelga de la pared, junto a la entrada.\n"
#define _LANG_JOB_ENTRANCE_SIGN_NO_JOB "Aquí no se enseña ningún oficio ahora mismo."
#define _LANG_JOB_ENTRANCE_SIGN_TITLE "Oficio: "
#define _LANG_JOB_ENTRANCE_SIGN_COMMANDS \
        "  alistarse    aprendes este oficio\n" + \
        "  renunciar    abandonas este oficio\n\n" + \
        "Se puede tener a la vez un oficio de cada tipo: obtención, creación y " + \
        "servicio. Después de alistarte en uno tendrás que esperar " + \
        (JOB_JOIN_WAIT / 3600) + " horas de juego antes de alistarte en otro del " + \
        "mismo tipo. Quien vuelve a un oficio que dejó recupera el nivel que tenía."

#define _LANG_JOB_ENTRANCE_NO_JOB "Aquí no se enseña ningún oficio ahora mismo.\n"
#define _LANG_JOB_ENTRANCE_ALREADY_MEMBER "Ya tienes este oficio.\n"
#define _LANG_JOB_ENTRANCE_OTHER_JOB "Ya tienes un oficio de este tipo, «" + \
        (string)held->query_short() + "»: tendrás que renunciar a él antes de " + \
        "aprender este.\n"
#define _LANG_JOB_ENTRANCE_NOT_LEGAL "No reúnes las condiciones para aprender " + \
        "este oficio.\n"
#define _LANG_JOB_ENTRANCE_TOO_SOON "Hace muy poco que te alistaste en un " + \
        "oficio de este tipo: tendrás que jugar " + seconds_to_time_string(wait) + \
        " más antes de alistarte en otro.\n"
#define _LANG_JOB_ENTRANCE_NOT_ADMITTED "Esta escuela solo admite a los suyos: " + \
        "no eres de los que aquí se alistan.\n"
#define _LANG_JOB_ENTRANCE_JOINED "Te alistas: desde hoy tienes el oficio «" + \
        (string)job->query_short() + "». Durante las próximas " + \
        (JOB_JOIN_WAIT / 3600) + " horas de juego no podrás alistarte en otro " + \
        "oficio del mismo tipo. En la sala principal de la casa, escribe " + \
        "'normas' para leer las normas del oficio.\n"
#define _LANG_JOB_ENTRANCE_JOINED_OTHERS me->query_cap_name() + " se alista " + \
        "para aprender el oficio.\n"
#define _LANG_JOB_ENTRANCE_NO_JOB_TO_LEAVE "No tienes este oficio.\n"
#define _LANG_JOB_ENTRANCE_CANNOT_LEAVE "Por alguna razón no te está permitido " + \
        "abandonar tu oficio.\n"
#define _LANG_JOB_ENTRANCE_LEAVE_CONFIRM "¿Seguro que quieres renunciar a este " + \
        "oficio? Conservarás tu nivel por si vuelves. (s/n) "
#define _LANG_JOB_ENTRANCE_LEAVE_CANCELLED "De acuerdo, sigues con el oficio.\n"
#define _LANG_JOB_ENTRANCE_LEFT "Renuncias al oficio.\n"

#define _LANG_JOB_ROOM_CMDS_RULES ({ "normas" })
#define _LANG_JOB_ROOM_CMDS_LEARN ({ "aprender" })
#define _LANG_JOB_ROOM_LEARN_NOT_MEMBER "Solo quienes tienen este oficio pueden aprender aquí.\n"
#define _LANG_JOB_ROOM_LEARNED "Aprendes " + implode(names, ", ") + ".\n"
#define _LANG_JOB_ROOM_LEARNED_OTHERS me->query_cap_name() + " estudia con los maestros del oficio.\n"
#define _LANG_JOB_ROOM_LEARN_NEXT "Ya sabes todo lo que el oficio enseña a tu nivel. Lo siguiente es " + \
        next_name + ", en el nivel " + next_level + ".\n"
#define _LANG_JOB_ROOM_LEARN_NOTHING "Ya sabes todo lo que el oficio puede enseñarte.\n"
#define _LANG_JOB_ROOM_SIGN_LONG "Un cartel cuelga de la pared con lo que se puede hacer aquí.\n"
#define _LANG_JOB_ROOM_SIGN_TEXT "Sala del oficio\n\n" + \
        "  normas     quién puede aprenderlo y las normas del oficio\n" + \
        "  coste      lo que te falta para tu siguiente nivel de oficio\n" + \
        "  aprender   los hechizos que el oficio enseña a tu nivel\n\n" + \
        "Solo quienes tienen el oficio pueden leer aquí sus normas. El oficio " + \
        "sube de nivel por sí solo, a medida que ganas su experiencia."
#define _LANG_JOB_ROOM_NO_JOB "Esta sala no pertenece a ningún oficio ahora mismo.\n"
#define _LANG_JOB_ROOM_NOT_MEMBER "Solo quienes tienen este oficio pueden leer " + \
        "aquí sus normas.\n"
