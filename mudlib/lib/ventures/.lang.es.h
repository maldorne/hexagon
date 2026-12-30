
// attendable.c

#define _LANG_ATT_NON_ATTENDABLE "Por diversas razones no pueden atenderte en este momento.\n"

// shop.c

#define _LANG_SHOP_SIGN_DESC "Es un pequeño cartel de madera.\n"
#define _LANG_SHOP_SIGN_INFO "" + \
    "Información sobre las tiendas:                       \n" + \
    "  - 'listar' para ver qué objetos están a la venta.  \n" + \
    "  - 'examinar <objeto>' para ver las condiciones     \n" + \
    "     de los objetos en venta (precio, estado, etc.)  \n" + \
    "  - 'comprar <objeto>' para comprar uno de los       \n" + \
    "     objetos que estén en venta.                     \n"
#define _LANG_SHOP_SIGN_INFO_SELL "" + \
    "  - 'valorar <objeto>' para saber cuánto te ofrecen  \n" + \
    "     en la tienda por tus pertenencias.              \n" + \
    "  - 'vender <objeto>' para vender algo que poseas.   \n"
#define _LANG_SHOP_STORE_IN_USE "El almacén está siendo utilizado, inténtalo de nuevo en unos segundos.\n"
#define _LANG_SHOP_STORE_FULL "El almacén ya está lleno, no se puede guardar nada más.\n"
#define _LANG_SHOP_DEFAULT_SELL_MSGS ({ "Vendes $ob$ por $money$.\n", "$client$ vende $ob$.\n" })
#define _LANG_SHOP_DEFAULT_BUY_MSGS ({ "Compras $ob$ por $money$.\n", "$client$ compra $ob$.\n" })
#define _LANG_SHOP_DEFAULT_VALUE_MSG "$ob$ está valorado en $money$.\n"
#define _LANG_SHOP_DEFAULT_BROWSE_MSG "$ob$ cuesta $money$, descripción:\n$extra$"
#define _LANG_SHOP_NOTHING_TO_VERB "Nada que " + query_verb() + ".\n"
#define _LANG_SHOP_NOT_FOUND "No encuentro " + str + ".\n"

#define _LANG_SHOP_VERBS_LIST ({ "listar" })
#define _LANG_SHOP_LIST_SUMMARY "Tenemos a la venta " + query_num(sizeof(all), 20) + " objetos:\n\n"
#define _LANG_SHOP_LIST_JUST_ONE "Sólo nos queda" + (list[name_list[i]][1]->query_plural_noun() ? "n " : " ") + list[name_list[i]][1]->query_numeral(name_list[i]) + " " + name_list[i] 
#define _LANG_SHOP_LIST_LOTS "Una gran selección de " + (string)list[name_list[i]][1]->query_plural()
#define _LANG_SHOP_LIST_EMPTY "El almacén está vacío en estos momentos.\n"
#define _LANG_SHOP_CLOSED_ONLY_LOOK "Puedes ver lo que hay, pero para comprar o vender tendrás que volver cuando atiendan.\n"

#define _LANG_SHOP_VERBS_SELL ({ "vender" })
#define _LANG_SHOP_ONLY_SELL "Esta tienda no compra mercancías.\n"
#define _LANG_SHOP_SELL_SYNTAX "Sintaxis: vender <objetos>\n"
#define _LANG_SHOP_NOT_THIS_TYPE "Esta tienda no admite ese tipo de objetos.\n"
#define _LANG_SHOP_SELL_NOT_MORE "Parece que ya tienen suficientes " + obs[0]->query_plural() + " en el almacén.\n"
#define _LANG_SHOP_SELL_TOO_MANY "No puedes vender todos esos objetos a la vez.\n"
#define _LANG_SHOP_SELL_NOT_THIS_TYPE "No puedes vender tu "+obs[i]->short()+", no pueden " + \
          "venderse este tipo de objetos.\n"
#define _LANG_SHOP_SELL_CANNOT_SELL "No puedes vender "+query_multiple_short(cannot)+", tal vez lo lleves puesto, " + \
        "o simplemente sea algo que aquí no aceptan.\n"
#define _LANG_SHOP_SELL_NOTHING "Nada que vender.\n"

#define _LANG_SHOP_VERBS_BROWSE ({ "examinar" })
#define _LANG_SHOP_BROWSE_SYNTAX "Sintaxis: examinar <objetos>\n"

#define _LANG_SHOP_VERBS_VALUE ({ "valorar" })
#define _LANG_SHOP_VALUE_SYNTAX "Sintaxis: valorar <objetos>\n"

#define _LANG_SHOP_VERBS_BUY ({ "comprar" })
#define _LANG_SHOP_BUY_SYNTAX "Sintaxis: comprar <objetos>\n"
#define _LANG_SHOP_BUY_TOO_MANY "No puedes comprar todos esos objetos a la vez.\n"
#define _LANG_SHOP_BUY_CANNOT_MOVE "No puedes coger " + query_multiple_short(cannot) + ".\n"
#define _LANG_SHOP_BUY_TOO_EXPENSIVE capitalize(query_multiple_short(too_much)) + " cuesta demasiado.\n"
#define _LANG_SHOP_BUY_NOTHING "Nada que comprar.\n"

#define _LANG_SHOP_VERBS_LOGS ({ "logs" })
#define _LANG_SHOP_LOGS_SYNTAX "Sintaxis: logs\n"
#define _LANG_SHOP_LOGS_EMPTY "El registro de actividades está vacío.\n"
#define _LANG_SHOP_LOGS_NO_PERMISSION "No tienes permiso para ver el registro de actividades.\n"

// pub.c

#define _LANG_PUB_SIGN_NAME "menú"
#define _LANG_PUB_SIGN_ALIASES ({ "menu" })
#define _LANG_PUB_SIGN_DESC "Es un pequeño menú en papel.\n"
#define _LANG_PUB_BUY_CMDS ({ "comprar", "pedir" })
#define _LANG_PUB_MENU_FOODS "Comida"
#define _LANG_PUB_MENU_DRINKS "Bebidas"
#define _LANG_PUB_MENU_ALCOHOL "Bebidas alcohólicas"
#define _LANG_PUB_MENU_INSTRUCTIONS "Utiliza 'pedir' o 'comprar' para encargar lo que te interese.\n"
#define _LANG_PUB_BUY_WHAT "¿" + capitalize(query_verb()) + " el qué?\n"
#define _LANG_PUB_BUY_SYNTAX query_verb() + " <algo> [para <jugador>]"
#define _LANG_PUB_BUY_PREPOSITION "para"
#define _LANG_BUY_FOR_NOT_HERE "Esa persona no parece estar aquí.\n"
#define _LANG_PUB_BUY_FOR_REJECT_MSG_ME forwho->query_cap_name() + " rechaza tu oferta.\n"
#define _LANG_PUB_BUY_FOR_REJECT_MSG_THEIR this_player()->query_cap_name() + " intenta invitarte a algo, pero lo rechazas.\n"
#define _LANG_PUB_BUY_FOR_REJECT_MSG_ENV this_player()->query_cap_name() + " intenta invitar a " + forwho->query_cap_name() + ", pero " + forwho->query_demonstrative() + " lo rechaza.\n"
#define _LANG_PUB_BUY_ITEM_NOT_FOUND "Lo siento, pero '"+str+"' no está disponible.\n"
#define _LANG_PUB_BUY_CANNOT_AFFORD "No puedes permitirte algo tan caro.\n"
#define _LANG_PUB_BUY_FOR_MSG_ME "Invitas a " + forwho->query_cap_name() + " a " + str + ".\n"
#define _LANG_PUB_BUY_FOR_MSG_THEIR this_player()->query_cap_name() + " te invita a " + str + ".\n"
#define _LANG_PUB_BUY_FOR_MSG_ENV this_player()->query_cap_name() + " invita a " + forwho->query_cap_name() + " a " + str + ".\n"

#define _LANG_PUB_DEFAULT_DRINK_MESS_ME "Te bebes un vaso de " + name
#define _LANG_PUB_DEFAULT_DRINK_MESS_OTHERS "se bebe un vaso de " + name
#define _LANG_PUB_DEFAULT_FOOD_MESS_ME "Te comes un plato de " + name
#define _LANG_PUB_DEFAULT_FOOD_MESS_OTHERS "se come un plato de " + name
#define _LANG_PUB_DEFAULT_MENU_HEADER "En el menú hay:"

// post office

#define _LANG_POST_OFFICE_MAIL_CMDS ({ "correo" })
#define _LANG_POST_OFFICE_NO_GUESTS "Los invitados no tienen buzón.\n"
#define _LANG_POST_OFFICE_BUSY "Termina primero lo que estás haciendo.\n"
#define _LANG_POST_OFFICE_SIGN_NAME "cartel"
#define _LANG_POST_OFFICE_SIGN_ALIASES ({ "cartel de correos" })
#define _LANG_POST_OFFICE_SIGN_DESC "Un cartel de metal clavado junto al mostrador.\n"
#define _LANG_POST_OFFICE_SIGN_TEXT "Oficina de correos\n\n" + \
  "correo             abre tu buzón\n" + \
  "correo <nombres>   escribe una carta\n\n" + \
  "Más en 'ayuda correo'. Una nota de un tablón\n" + \
  "se responde por carta con 'mudmail <número>'."

// treasury-actions.c

#define _LANG_TREASURY_SIGN_LONG "Un cartel junto a las arcas dice cómo se usa la tesorería.\n"
#define _LANG_TREASURY_SIGN_ALIASES ({ "placa" })
#define _LANG_TREASURY_SIGN_TITLE "Tesorería"
#define _LANG_TREASURY_SIGN_TEXT "" + \
        "  ingresar        guardas monedas en las arcas\n" + \
        "  sacar           retiras monedas (tesoreros)\n" + \
        "  balance         cuánto hay en las arcas (tesoreros)\n" + \
        "  tesorero        quiénes llevan las cuentas\n" + \
        "  transacciones   los últimos movimientos (administradores)\n" + \
        "  añadir <nombre> nombra o quita un tesorero (administradores)\n" + \
        "  borrar          vacía la lista de movimientos (administradores)\n\n" + \
        "Las monedas se dan así: ingresar 10 monedas de oro."
#define _LANG_TREASURY_VERBS_DEPOSIT ({ "ingresar", "depositar" })
#define _LANG_TREASURY_VERBS_WITHDRAW ({ "sacar" })
#define _LANG_TREASURY_VERBS_BALANCE ({ "balance", "fondos" })
#define _LANG_TREASURY_VERBS_TREASURERS ({ "tesorero", "tes" })
#define _LANG_TREASURY_VERBS_MOVEMENTS ({ "transacciones", "transaccion", "transacción", \
                                          "tran", "log", "logs" })
#define _LANG_TREASURY_VERBS_ADD_TREASURER ({ "añadir", "anadir", "anyadir" })
#define _LANG_TREASURY_VERBS_ADD_ADMIN ({ "administrador", "admin" })
#define _LANG_TREASURY_VERBS_CLEAR ({ "borrar" })
#define _LANG_TREASURY_VERBS_PLUNDER ({ "saquear" })
#define _LANG_TREASURY_COIN_FORMATS ({ "%d monedas de %s", "%d moneda de %s", "%d %s" })
#define _LANG_TREASURY_LOG_AT " el "
#define _LANG_TREASURY_SYNTAX_COINS "Sintaxis: " + query_verb() + " <cantidad> monedas de <tipo>\n"
#define _LANG_TREASURY_NOT_LEGAL_TENDER "Esas monedas no son de curso legal en los Reinos.\n"
#define _LANG_TREASURY_NOT_ENOUGH_COINS "No llevas tantas monedas.\n"
#define _LANG_TREASURY_LOG_DEPOSIT who->query_cap_name() + " ingresó " + coins_text(coins[2])
#define _LANG_TREASURY_DEPOSITED "Ingresas " + coins_text(coins[2]) + " en la tesorería.\n"
#define _LANG_TREASURY_DEPOSITED_OTHERS who->query_cap_name() + " ingresa algo de dinero en la tesorería.\n"
#define _LANG_TREASURY_WITHDRAW_NOT_KEEPER "Solo los tesoreros y administradores pueden sacar dinero de las arcas.\n"
#define _LANG_TREASURY_WITHDRAW_ZERO "Muy bien pues si solo quieres 0 ya las tienes.\n"
#define _LANG_TREASURY_NOT_ENOUGH_MONEY "No hay suficiente dinero en la tesorería.\n"
#define _LANG_TREASURY_LOG_WITHDRAW who->query_cap_name() + " retiró " + coins_text(coins[2])
#define _LANG_TREASURY_WITHDRAWN "Sacas " + coins_text(coins[2]) + " de la tesorería.\n"
#define _LANG_TREASURY_WITHDRAWN_OTHERS who->query_cap_name() + " saca algo de dinero de la tesorería.\n"
#define _LANG_TREASURY_BALANCE_NOT_KEEPER "Solo los tesoreros y administradores pueden estimar el balance.\n"
#define _LANG_TREASURY_EMPTY "Las arcas de la tesorería están vacías.\n"
#define _LANG_TREASURY_BALANCE "Hay " + coins_text(coppers) + " en la tesorería.\n"
#define _LANG_TREASURY_TREASURERS_HEADER "Los tesoreros de esta tesorería son:\n" + \
        "------------------------------------\n"
#define _LANG_TREASURY_ADMINS_HEADER "\nLos administradores de esta tesorería son:\n" + \
        "------------------------------------------\n"
#define _LANG_TREASURY_MOVEMENTS_NOT_ALLOWED "No tienes permiso para ver las transacciones.\n"
#define _LANG_TREASURY_MOVEMENTS_NONE "No hay registro de acciones de la tesorería.\n"
#define _LANG_TREASURY_TREASURER_SYNTAX "Sintaxis: " + query_verb() + " <nombre>\n\n" + \
        "Nota: Si <nombre> ya es un tesorero, será borrado de la lista. " + \
        "Comando ejecutable solo por Administradores.\n"
#define _LANG_TREASURY_NOT_ONLINE "No hay nadie conectado en este momento con ese nombre.\n"
#define _LANG_TREASURY_LOG_TREASURER_ADDED "TESORERO: " + who->query_cap_name() + " añadió a " + \
        capitalize(name) + " como tesorero"
#define _LANG_TREASURY_TREASURER_ADDED capitalize(name) + " ha sido añadido como tesorero.\n"
#define _LANG_TREASURY_LOG_TREASURER_REMOVED "TESORERO: " + who->query_cap_name() + " eliminó a " + \
        capitalize(name) + " como tesorero"
#define _LANG_TREASURY_TREASURER_REMOVED capitalize(name) + " ha sido eliminado como tesorero.\n"
#define _LANG_TREASURY_ADMIN_NOT_CODER "Solo los inmortales pueden añadir o expulsar administradores.\n"
#define _LANG_TREASURY_ADMIN_NOT_ONLINE capitalize(name) + " tiene que estar conectado para " + \
        "añadirle como administrador.\n"
#define _LANG_TREASURY_LOG_ADMIN_ADDED "ADMINISTRADOR: " + who->query_cap_name() + " añadió a " + \
        capitalize(name) + " como administrador"
#define _LANG_TREASURY_ADMIN_ADDED capitalize(name) + " es ahora administrador de la tesorería.\n"
#define _LANG_TREASURY_ADMIN_ADDED_TARGET "Eres administrador de esta tesorería.\n"
#define _LANG_TREASURY_LOG_ADMIN_REMOVED "ADMINISTRADOR: " + who->query_cap_name() + " eliminó a " + \
        capitalize(name) + " como administrador"
#define _LANG_TREASURY_ADMIN_REMOVED capitalize(name) + " ha sido eliminado como administrador.\n"
#define _LANG_TREASURY_CLEAR_NOT_ADMIN "Solo los administradores de la tesorería pueden borrar las transacciones.\n"
#define _LANG_TREASURY_CLEARING "Borrando el registro de transacciones...\n"
#define _LANG_TREASURY_NO_PLUNDER "Esta tesorería no es asaltable.\n"
