// job entrances and job rooms. `me` is the player joining or leaving, `held`
// the job of the same kind they already hold, `job`
// the job object

#define _LANG_JOB_ENTRANCE_CMDS_JOIN ({ "join" })
#define _LANG_JOB_ENTRANCE_CMDS_LEAVE ({ "leave" })
#define _LANG_JOB_ENTRANCE_YES ({ "y", "yes" })

#define _LANG_JOB_ENTRANCE_SIGN_LONG "A sign hangs on the wall, by the entrance.\n"
#define _LANG_JOB_ENTRANCE_SIGN_NO_JOB "No job is taught here right now."
#define _LANG_JOB_ENTRANCE_SIGN_TITLE "Job: "
#define _LANG_JOB_ENTRANCE_SIGN_COMMANDS \
        "  join         you take up this job\n" + \
        "  leave        you give up this job\n\n" + \
        "One job of each kind may be held at once: gathering, crafting and " + \
        "service. After joining one you will have to wait " + \
        (JOB_JOIN_WAIT / 3600) + " hours of play before joining another of the " + \
        "same kind. Whoever comes back to a job they left gets back the level they had."

#define _LANG_JOB_ENTRANCE_NO_JOB "No job is taught here right now.\n"
#define _LANG_JOB_ENTRANCE_ALREADY_MEMBER "You already have this job.\n"
#define _LANG_JOB_ENTRANCE_OTHER_JOB "You already have a job of this kind, \"" + \
        (string)held->query_short() + "\": you will have to give it up before " + \
        "learning this one.\n"
#define _LANG_JOB_ENTRANCE_NOT_LEGAL "You do not meet the conditions to take up " + \
        "this job.\n"
#define _LANG_JOB_ENTRANCE_TOO_SOON "You joined a job of this kind not long " + \
        "ago: you will have to play " + seconds_to_time_string(wait) + \
        " more before joining another.\n"
#define _LANG_JOB_ENTRANCE_NOT_ADMITTED "This school only admits its own people: you are " + \
        "not of those it enrols.\n"
#define _LANG_JOB_ENTRANCE_JOINED "You join: from today you have the job \"" + \
        (string)job->query_short() + "\". For the next " + \
        (JOB_JOIN_WAIT / 3600) + " hours of play you cannot join another job " + \
        "of the same kind. In the main hall of the house, type 'rules' to read " + \
        "the rules of the job.\n"
#define _LANG_JOB_ENTRANCE_JOINED_OTHERS me->query_cap_name() + " joins to " + \
        "learn the job.\n"
#define _LANG_JOB_ENTRANCE_NO_JOB_TO_LEAVE "You do not have this job.\n"
#define _LANG_JOB_ENTRANCE_CANNOT_LEAVE "For some reason you are not allowed to " + \
        "give up your job.\n"
#define _LANG_JOB_ENTRANCE_LEAVE_CONFIRM "Do you really want to give up this " + \
        "job? You will keep your level in case you come back. (y/n) "
#define _LANG_JOB_ENTRANCE_LEAVE_CANCELLED "All right, you keep the job.\n"
#define _LANG_JOB_ENTRANCE_LEFT "You give up the job.\n"

#define _LANG_JOB_ROOM_CMDS_RULES ({ "rules" })
#define _LANG_JOB_ROOM_CMDS_LEARN ({ "learn" })
#define _LANG_JOB_ROOM_LEARN_NOT_MEMBER "Only those who hold this job may learn here.\n"
#define _LANG_JOB_ROOM_LEARNED "You learn " + implode(names, ", ") + ".\n"
#define _LANG_JOB_ROOM_LEARNED_OTHERS me->query_cap_name() + " studies with the masters of the job.\n"
#define _LANG_JOB_ROOM_LEARN_NEXT "You know everything the job teaches at your level. Next comes " + \
        next_name + ", at level " + next_level + ".\n"
#define _LANG_JOB_ROOM_LEARN_NOTHING "You know everything the job can teach you.\n"
#define _LANG_JOB_ROOM_SIGN_LONG "A sign on the wall says what can be done here.\n"
#define _LANG_JOB_ROOM_SIGN_TEXT "Job hall\n\n" + \
        "  rules      who may take it up and the rules of the job\n" + \
        "  cost       what your next job level asks\n" + \
        "  learn      the spells the job teaches at your level\n\n" + \
        "Only those who hold the job may read its rules here. The job goes up " + \
        "a level by itself, as you earn its experience."
#define _LANG_JOB_ROOM_NO_JOB "This hall belongs to no job right now.\n"
#define _LANG_JOB_ROOM_NOT_MEMBER "Only those who hold this job may read its " + \
        "rules here.\n"
