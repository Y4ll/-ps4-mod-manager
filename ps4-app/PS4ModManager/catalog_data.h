// AUTO-GENERADO por tools/gen_catalog.py -- no editar a mano
#pragma once
struct Mod { const char *name, *ver, *type, *cusa, *activate, *desc, *url, *file; };
struct Game { const char *name; const char *region; const char *cusa; int first; int count; };
static const Mod MODS[] = {
  {"Lotus Menu","1.48","sprx","CUSA00419","R1 + Square","Mod menu clasico para GTA V PS4 USA. Por 0x199, portado a GoldenHEN por illusion0001. God Mode, dinero, spawn vehiculos, teletransporte.","https://github.com/illusion0001/PS4-GTAV-Lotus-SPRX-Release/releases/latest/download/gtaPayload_148.sprx","gtaPayload_148.sprx"},
  {"Lotus Menu (1.27)","1.27","sprx","CUSA00419","R1 + Square","Version de Lotus para GTA V 1.27 en PS4 USA.","https://github.com/illusion0001/PS4-GTAV-Lotus-SPRX-Release/releases/latest/download/gtaPayload_127.sprx","gtaPayload_127.sprx"},
  {"Velora Menu 1.5","1.5","sprx","CUSA00419","","Menu premium con interfaz limpia. Compatible con CUSA00419 y CUSA00411. Version standalone para GTA V 1.57.","https://raw.githubusercontent.com/Speedy-away/whatsite/86d5e810db6b7f9240cf434f17c76514bb70b77e/downloads/ps4/GTA5/157/Velora.sprx","Velora.sprx"},
  {"Cyprus","1.57","sprx","CUSA00419","","Menu completo con builds para 1.53, 1.54, 1.55 y 1.57. Compatible USA y EUR.","https://raw.githubusercontent.com/Speedy-away/whatsite/86d5e810db6b7f9240cf434f17c76514bb70b77e/downloads/ps4-ps5/gta5-cyprus-1-57/CyprusMenu.prx","CyprusMenu.prx"},
  {"Beach Menu","1.57","sprx","CUSA00419","","Menu popular con soporte para multiples versiones: 1.46, 1.48, 1.52, 1.53, 1.56, 1.57. Compatible USA y EUR.","https://raw.githubusercontent.com/Speedy-away/whatsite/86d5e810db6b7f9240cf434f17c76514bb70b77e/downloads/ps4-ps5/gta5-beach-1-57/BeachMenu157.prx","BeachMenu157.prx"},
  {"GTA V GoldHEN Menu","1.0.0","prx","CUSA00411","L1 + D-Pad Derecha","Mod menu Story Mode hecho para GoldenHEN Plugin Loader. Version EUR. FW 13.02.","https://github.com/aleksa2137/GTA5-PS4-ModMenu/releases/download/v1.0.0/gtav_menu.prx","gtav_menu_eur.prx"},
  {"Velora Menu 1.5 (EUR)","1.5","sprx","CUSA00411","","Version EUR. Compatible con CUSA00411. GTA V 1.57.","https://raw.githubusercontent.com/Speedy-away/whatsite/86d5e810db6b7f9240cf434f17c76514bb70b77e/downloads/ps4/GTA5/157/Velora.sprx","Velora.sprx"},
  {"Cyprus (EUR)","1.57","sprx","CUSA00411","","Version EUR CUSA00411. GTA V 1.57.","https://raw.githubusercontent.com/Speedy-away/whatsite/86d5e810db6b7f9240cf434f17c76514bb70b77e/downloads/ps4-ps5/gta5-cyprus-1-57/CyprusMenu.prx","CyprusMenu.prx"},
  {"Lotus Menu (JPN/AS)","1.48","sprx","CUSA00419","R1 + Square","GTA V en Japon/Asia usa CUSA00419. Mismo archivo que USA.","https://github.com/illusion0001/PS4-GTAV-Lotus-SPRX-Release/releases/latest/download/gtaPayload_148.sprx","gtaPayload_148_jpn.sprx"},
  {"Havana Mod Menu","1.20","sprx","CUSA08519","R1 + Square","Mod menu para RDR2 en PS4. Por illusion0001. Requiere RDR2 update 1.29 o 1.32. GoldenHEN 2.3+.","https://github.com/illusion0001/PS4-RDR2-Havana-Mod-Menu-Releases/releases/latest/download/rdr3Payload_132.sprx","rdr3Payload_132.sprx"},
  {"Havana Mod Menu (1.29)","1.20","sprx","CUSA08519","R1 + Square","Version para RDR2 1.29. Por illusion0001.","https://github.com/illusion0001/PS4-RDR2-Havana-Mod-Menu-Releases/releases/latest/download/rdr3Payload_129.sprx","rdr3Payload_129.sprx"},
  {"Ace-High v1.1","1.1","sprx","CUSA08519","","Mod menu RDR2 1.32. CUSA08519 (USA) y CUSA03041. GoldenHEN Plugin Loader requerido. Solo single-player.","https://github.com/BigmanModz420/Ace-High/releases/download/v1.1/Ace-High.prx","Ace-High.prx"},
  {"Havana Mod Menu (EUR)","1.20","sprx","CUSA08529","R1 + Square","Version EUR. Verifica tu version del juego.","https://github.com/illusion0001/PS4-RDR2-Havana-Mod-Menu-Releases/releases/latest/download/rdr3Payload_132.sprx","rdr3Payload_132_eur.sprx"},
  {"Ace-High v1.1 (EUR)","1.1","sprx","CUSA08529","","Mod menu RDR2 1.32. Version EUR.","https://github.com/BigmanModz420/Ace-High/releases/download/v1.1/Ace-High.prx","Ace-High_eur.prx"},
  {"Havana Mod Menu (JPN)","1.20","sprx","CUSA08519","R1 + Square","RDR2 JPN/AS usa CUSA08519.","https://github.com/illusion0001/PS4-RDR2-Havana-Mod-Menu-Releases/releases/latest/download/rdr3Payload_132.sprx","rdr3Payload_132_jpn.sprx"},
};
static const Game GAMES[] = {
  {"Grand Theft Auto V","USA","CUSA00419",0,5},
  {"Grand Theft Auto V","EUR","CUSA00411",5,3},
  {"Grand Theft Auto V","JPN","CUSA00419",8,1},
  {"Red Dead Redemption 2","USA","CUSA08519",9,3},
  {"Red Dead Redemption 2","EUR","CUSA08529",12,2},
  {"Red Dead Redemption 2","JPN","CUSA08519",14,1},
};
static const int N_GAMES = 6;
