/**
 * @file		api.h
 * @brief	Graphics engine API export/import macro definition
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#ifdef _WINDOWS
   #ifdef GRAPHICS_ENGINE_EXPORTS
      /** Exports (when building the engine) or imports (when building the client) a symbol of the DLL */
      #define ENG_API __declspec(dllexport)
   #else
      #define ENG_API __declspec(dllimport)
   #endif

   #pragma warning(disable : 4251)
#else
   #define ENG_API
#endif
