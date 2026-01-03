#ifndef REGISTRODEPURACAO_H
#define REGISTRODEPURACAO_H

#include "ConfiguracaoDepuracaoCartaoSd.h"

void executarLogCartaoSd(const char *formato, ...);

#ifdef HABILITAR_LOG_CARTAO_SD
	#define LOG_CARTAO_SD(...) executarLogCartaoSd(__VA_ARGS__)
#else
	#define LOG_CARTAO_SD(...) do { } while (0)
#endif

#endif
