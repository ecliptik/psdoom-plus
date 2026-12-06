// ps_gl.h - psDooM's floating pid/name labels in DSDA-Doom's GL renderer
//
// The software renderer draws a label as it draws the sprite (r_things.c).
// In GL, gld_ProjectSprite notes each labelled sprite it keeps (GL space,
// top corners) and HU_Drawer projects and draws the labels in its 2D pass.
//
// Copyright (C) 2026 psdoom-plus contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef PS_GL_H
#define PS_GL_H

void	PSE_DsdaGLLabelsReset (void);	// gld_StartDrawScene
void	PSE_DsdaGLLabel (long pid, const char* label, float xl, float zl,
	float xr, float zr, float top, int fx, int fy);	// gld_ProjectSprite
void	PSE_DsdaDrawGLLabels (void);	// HU_Drawer, GL only

#endif
