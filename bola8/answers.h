/*
  answers.h — Oracle answers per mode (Magic 8-Ball)
  --------------------------------------------------------------
  ~20 per mode. Short phrases, plain ASCII (no accents or "ñ")
  so the default font draws them correctly.

  CUSTOMIZE: edit the answers as you like! Keep them short
  (they word-wrap at 14 characters per line, max 4 lines).

  Array order MUST match MODES[] in the sketch:
     0 = Amor   1 = Destino   2 = Advertencia   3 = Si/No
*/
#ifndef ANSWERS_H
#define ANSWERS_H

#include <Arduino.h>

const char* const ANS_LOVE[] = {
  "El amor llega",       "Ten paciencia",        "Abre tu corazon",
  "Alguien te observa",  "Suelta el pasado",     "Un reencuentro viene",
  "Confia en ti",        "No fuerces nada",      "El destino los une",
  "Escucha tu intuicion","Llega un aviso",       "Se sincera",
  "Date tiempo",         "Si, es correspondido", "Cuida lo que tienes",
  "Un nuevo comienzo",   "El silencio habla",    "Perdona y avanza",
  "Tu luz atrae",        "Pronto sonreiras"
};

const char* const ANS_DESTINY[] = {
  "El camino se abre",   "Confia en el proceso", "Grandes cambios vienen",
  "Todo a su tiempo",    "Da el primer paso",    "El universo conspira",
  "Una puerta se cierra","Otra se abre",         "Sigue tu corazon",
  "La suerte te sonrie", "No temas al cambio",   "Tu momento llega",
  "Persiste y venceras", "El azar te favorece",  "Observa los signos",
  "Un giro inesperado",  "Siembra hoy",          "Cosecharas luego",
  "El destino es tuyo",  "Avanza sin miedo"
};

const char* const ANS_WARNING[] = {
  "Ten cuidado",         "No confies tan rapido","Piensa antes de actuar",
  "Algo se oculta",      "Revisa tus pasos",     "No todo es lo que ves",
  "Guarda tus secretos", "Evita esa decision",   "Espera un aviso",
  "Cuida tus palabras",  "Alguien no es sincero","Detente y observa",
  "No ignores tu instinto","El apuro trae errores","Protege tu energia",
  "Peligro en el camino","No prestes lo que amas","Se prudente hoy",
  "Escucha esa duda",    "Mira bien antes"
};

const char* const ANS_YESNO[] = {
  "Si",                  "No",                   "Tal vez",
  "Sin duda",            "Pregunta luego",       "Todo indica que si",
  "No cuentes con ello", "Muy probable",         "Lo veo dificil",
  "Confia: si",          "Mejor no",             "El futuro es incierto",
  "Definitivamente si",  "Definitivamente no",   "Los astros dicen si",
  "No es el momento",    "Persiste y sera si",   "La respuesta es no",
  "Quizas pronto",       "Si, pero espera"
};

// Table per mode + how many answers each one has
const char* const* const ANSWERS[4] = {
  ANS_LOVE, ANS_DESTINY, ANS_WARNING, ANS_YESNO
};
const uint8_t N_ANSWERS[4] = {
  sizeof(ANS_LOVE)    / sizeof(char*),
  sizeof(ANS_DESTINY) / sizeof(char*),
  sizeof(ANS_WARNING) / sizeof(char*),
  sizeof(ANS_YESNO)   / sizeof(char*)
};

#endif // ANSWERS_H
