#include "RegistroDepuracao.h"

#ifdef HABILITAR_LOG_CARTAO_SD
	#include <stdarg.h>
	#include <stdio.h>

	void executarLogCartaoSd(const char *formato, ...)
	{
		if (formato == nullptr)
		{
			return;
		}

		va_list lista_argumentos;
		va_start(lista_argumentos, formato);
		vprintf(formato, lista_argumentos);
		va_end(lista_argumentos);
	}
#else
	void executarLogCartaoSd(const char *, ...)
	{
	}
#endif
