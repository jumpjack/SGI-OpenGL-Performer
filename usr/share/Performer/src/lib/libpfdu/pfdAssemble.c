/*
 * pfdAssemble.c
 *
 * $Revision: 1.2 $
 * $Date: 2005/06/24 00:50:43 $
 *
 * Copyright 2005, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * UNPUBLISHED -- Rights reserved under the copyright laws of the United
 * States.   Use of a copyright notice is precautionary only and does not
 * imply publication or disclosure.
 *
 * U.S. GOVERNMENT RESTRICTED RIGHTS LEGEND:
 * Use, duplication or disclosure by the Government is subject to restrictions
 * as set forth in FAR 52.227.19(c)(2) or subparagraph (c)(1)(ii) of the Rights
 * in Technical Data and Computer Software clause at DFARS 252.227-7013 and/or
 * in similar or successor clauses in the FAR, or the DOD or NASA FAR
 * Supplement.  Contractor/manufacturer is Silicon Graphics, Inc.,
 * 2011 N. Shoreline Blvd. Mountain View, CA 94039-7311.
 *
 * THE CONTENT OF THIS WORK CONTAINS CONFIDENTIAL AND PROPRIETARY
 * INFORMATION OF SILICON GRAPHICS, INC. ANY DUPLICATION, MODIFICATION,
 * DISTRIBUTION, OR DISCLOSURE IN ANY FORM, IN WHOLE, OR IN PART, IS STRICTLY
 * PROHIBITED WITHOUT THE PRIOR EXPRESS WRITTEN PERMISSION OF SILICON
 * GRAPHICS, INC.
 *
 */

#include <stdlib.h>
#include <string.h>
#include <Performer/pfdu.h>

PFDUDLLEXPORT
unsigned char *pfdAssembleData(int uncompressedSize,
		      int compressedSize,
		      unsigned char **data,
		      int compressionMethod,
		      int chunkSize)
{
  /* if compression is 0 then compressedSize should be == to 
   *  uncompressedSize but let's do it this way just to make sure ...
   */
  int i;
  int inputDataSize = 
    compressionMethod == 0 ? uncompressedSize : compressedSize;
  int numChunks = inputDataSize / chunkSize; 
  unsigned char *memory = NULL;
  unsigned char *compressedMemory = NULL;

  if((inputDataSize % chunkSize) != 0)
    numChunks++;

  memory = (unsigned char *)pfMalloc(uncompressedSize,pfGetSharedArena());
  if(!memory) {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,
	     "pfdAssembleData(): unable to alloc %d bytes",
	     uncompressedSize);
    return NULL;
  }

  if(compressedSize != uncompressedSize) {
    compressedMemory = (unsigned char *)pfMalloc(compressedSize, 
    	pfGetSharedArena());
    if(!compressedMemory) {
      pfNotify(PFNFY_WARN,PFNFY_PRINT,
	       "pfdAssembleData(): unable to alloc %d bytes",
	       compressedSize);
      pfFree(memory);
      return NULL;
    }
    /* assemble compressed the chunks now */
    for(i=0; i<numChunks-1; i++)
      memcpy(compressedMemory + chunkSize * i, data[i], chunkSize);  
    /* last chunk may be a little bit smaller than the others */
    memcpy(compressedMemory + chunkSize * i, data[i], 
	   compressedSize - chunkSize * (numChunks-1));
    
    if(compressionMethod == 1) { /* RLE, only thing we know for now */
      int j;
      unsigned char frequency, value;
      unsigned char *p = memory;
      unsigned char *x = compressedMemory; 

      /* time to decompress the data ... */
      for(j=0; j<compressedSize/2; j++) {
        frequency = *x++;
        value = *x++;
        memset(p, value, frequency);
        p += frequency;
      }
  
      /* we're done with the compressed assy of memory now so let's free it. */
      pfFree(compressedMemory);
    } else {
      pfNotify(PFNFY_WARN,PFNFY_PRINT,
	       "pfdAssembleData(): unknown compression method: %d",
	compressionMethod);
      pfFree(memory);
      pfFree(compressedMemory);
      return NULL;  
    }
  } else {
    /* else assemble the uncompressed chunks now */
    for(i=0; i<numChunks-1; i++) 
      memcpy(memory + chunkSize * i, data[i], chunkSize);
    /* last chunk may be a little bit smaller than the others */
    memcpy(memory + chunkSize * i, data[i], 
	   uncompressedSize - chunkSize * (numChunks-1));
  }

  return memory;
}
