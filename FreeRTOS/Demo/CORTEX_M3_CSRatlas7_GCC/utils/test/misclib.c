/******************************************************************************
 * misclib.c - Misc Libary for utils
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Library include files. */
#include "ctypes.h"

UINT32 strtoul (char *str, char **ptr, int base)
{
	unsigned long rvalue = 0;
	int neg = 0;
	int c;

	/* Validate parameters */
	if ((str != NULL) && (base >= 0) && (base <= 36))
	{
		/* Skip leading white spaces */
		while (isspace(*str))
			++str;

		/* Check for notations */
		switch (str[0])
		{
		case '0':
			if (base == 0)
			{
				if ((str[1] == 'x') || (str[1] == 'X'))
				{
					base = 16;
					str += 2;
				}
				else
				{
					base = 8;
					str++;
				}
			}
			break;

		case '-':
			neg = 1;
			str++;
			break;

		case '+':
			str++;
			break;

		default:
			break;
		}

		if (base == 0)
			base = 10;

		/* Valid "digits" are 0..9, A..Z, a..z */
		while (isalnum(c = *str))
		{
			/* Convert char to num in 0..36 */
			if ((c -= ('a' - 10)) < 10)	 /* 'a'..'z' */
			{
				if ((c += ('a' - 'A')) < 10)     /* 'A'..'Z' */
					c += ('A' - '0' - 10);	/* '0'..'9' */
			}

			/* check c against base */
			if (c >= base)
				break;

			if (neg)
				rvalue = (rvalue * base) - c;
			else
				rvalue = (rvalue * base) + c;

			++str;
		}
	}

	/* Upon exit, 'str' points to the character at which valid info */
	/* STOPS.  No chars including and beyond 'str' are used.	*/

	if (ptr != NULL)
		*ptr = str;

	return rvalue;
}

