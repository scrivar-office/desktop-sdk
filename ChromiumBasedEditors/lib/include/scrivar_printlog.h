/*
 * Copyright (C) Ascensio System SIA, 2009-2026
 *
 * This program is a free software product. You can redistribute it and/or
 * modify it under the terms of the GNU Affero General Public License (AGPL)
 * version 3 as published by the Free Software Foundation, together with the
 * additional terms provided in the LICENSE file.
 *
 * This program is distributed WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. For
 * details, see the GNU AGPL at: https://www.gnu.org/licenses/agpl-3.0.html
 *
 * You can contact Ascensio System SIA by email at info@onlyoffice.com
 * or by postal mail at 20A-6 Ernesta Birznieka-Upisha Street, Riga,
 * LV-1050, Latvia, European Union.
 *
 * The interactive user interfaces in modified versions of the Program
 * are required to display Appropriate Legal Notices in accordance with
 * Section 5 of the GNU AGPL version 3.
 *
 * No trademark rights are granted under this License.
 *
 * All non-code elements of the Product, including illustrations,
 * icon sets, and technical writing content, are licensed under the
 * Creative Commons Attribution-ShareAlike 4.0 International License:
 * https://creativecommons.org/licenses/by-sa/4.0/legalcode
 *
 * This license applies only to such non-code elements and does not
 * modify or replace the licensing terms applicable to the Program's
 * source code, which remains licensed under the GNU Affero General
 * Public License v3.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */

// Modified by Scrivar Inc. (2026-12): file added for Scrivar Office.
//
// SCRIVAR-PRINT: opt-in print diagnostics (support ticket 3509a5c2, Windows
// printing blank pages). OFF unless the environment variable SCRIVAR_PRINT_LOG
// is set (any value). When on, one line per event is appended to
//   Windows: %TEMP%\scrivar-print.log
//   other:   $TMPDIR/scrivar-print-<uid>.log (or /tmp), mode 0600, no symlinks
// Nothing about the document's content is written, only sizes, counts and
// flags, so a customer can send the file to support.

#ifndef SCRIVAR_PRINTLOG_H
#define SCRIVAR_PRINTLOG_H

#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <string>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif

namespace NSScrivarPrintLog
{
	inline bool IsEnabled()
	{
		static int s_nEnabled = -1;
		if (s_nEnabled < 0)
			s_nEnabled = (NULL != std::getenv("SCRIVAR_PRINT_LOG")) ? 1 : 0;
		return (1 == s_nEnabled);
	}

	// Windows: %TEMP% is per-user (under the profile), so a fixed name is safe.
	// POSIX: the temp dir may be the shared /tmp, so the name carries the uid
	// and the file is opened with O_NOFOLLOW, mode 0600 (no symlink planting,
	// not readable by other users).
	inline std::string LogPath()
	{
		const char* pDir = std::getenv("TEMP");
		if (!pDir) pDir = std::getenv("TMP");
		if (!pDir) pDir = std::getenv("TMPDIR");
#ifdef _WIN32
		std::string sDir = pDir ? pDir : ".";
		return sDir + "\\scrivar-print.log";
#else
		std::string sDir = pDir ? pDir : "/tmp";
		return sDir + "/scrivar-print-" + std::to_string((unsigned long)getuid()) + ".log";
#endif
	}

	inline FILE* OpenLog()
	{
#ifdef _WIN32
		return std::fopen(LogPath().c_str(), "a");
#else
		int fd = open(LogPath().c_str(), O_WRONLY | O_CREAT | O_APPEND | O_NOFOLLOW | O_CLOEXEC, 0600);
		if (fd < 0)
			return NULL;
		FILE* pFile = fdopen(fd, "a");
		if (!pFile)
			close(fd);
		return pFile;
#endif
	}

	inline void Write(const char* format, ...)
	{
		if (!IsEnabled())
			return;
		FILE* pFile = OpenLog();
		if (!pFile)
			return;
		va_list args;
		va_start(args, format);
		std::vfprintf(pFile, format, args);
		va_end(args);
		std::fputc('\n', pFile);
		std::fclose(pFile);
	}
}

// IRenderer additional-param id: the renderer had text it could not draw
// because no font face could be loaded for it (CQRenderer, Windows/Linux
// vector print path). Queried with IRenderer::IsExistAdditionalParam.
#define SCRIVAR_ADDITIONAL_PARAM_FONT_FAILED 0x5C01

#endif // SCRIVAR_PRINTLOG_H
