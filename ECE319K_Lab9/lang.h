#define ENGLISH 0
#define SPANISH 1
#define LANGUAGE_SELECT 0
#define CHOOSE_SAVE 1
#define SAVESD 2
#define LOADSD 3
#define SAVING 4
#define LOADING 5
#define SCORE 6
#define GAME_OVER 7
uint8_t language;
char str1[] = "English";
char str2[] = "Espa\xA4ol";
char str3[] = "Choose save or load";
char str4[] = "Elija guardar o cargar";
char str5[] = "save";
char str6[] = "guardar";
char str7[] = "load";
char str8[] = "cargar";
char str9[] = "saving";
char str10[] = "guardando";
char str11[] = "loading";
char str12[] = "cargando";
char str13[] = "Score: ";
char str14[] = "Puntuaci\xF3n: ";
char str15[] = "Game Over";
char str16[] = "Fin del Juego";

char *Phrases[8][2]={
  {str1, str2},
  {str3, str4},
  {str5, str6},
  {str7, str8},
  {str9, str10},
  {str11, str12},
  {str13, str14},
  {str15, str16}
};