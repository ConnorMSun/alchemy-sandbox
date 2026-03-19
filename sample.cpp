#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <vector>

#ifdef WIN32
#include <windows.h>
#pragma warning(disable:4996)
#endif

#ifdef __APPLE__
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#else
#include "glew.h"
#include <GL/gl.h>
#include <GL/glu.h>
#endif

#include "glut.h"
#include "glslprogram.h"

#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER GL_FRAMEBUFFER_EXT
#define GL_COLOR_ATTACHMENT0 GL_COLOR_ATTACHMENT0_EXT
#define GL_COLOR_ATTACHMENT1 GL_COLOR_ATTACHMENT1_EXT
#define GL_FRAMEBUFFER_COMPLETE GL_FRAMEBUFFER_COMPLETE_EXT
#define glBindFramebuffer glBindFramebufferEXT
#define glGenFramebuffers glGenFramebuffersEXT
#define glFramebufferTexture2D glFramebufferTexture2DEXT
#define glCheckFramebufferStatus glCheckFramebufferStatusEXT
#endif

const char *window_title = "CS457 Final Project - Alchemy Sandbox";
const int escape_key = 0x1b;
const int init_window_size = 900;

int main_window = 0;
int window_width = init_window_size;
int window_height = init_window_size;

GLSLProgram update_prog;
GLSLProgram display_prog;

GLuint sim_fbo = 0;
GLuint liquid_tex[2] = {0, 0};
GLuint effect_tex[2] = {0, 0};
GLuint terrain_mask_tex = 0;
std::vector<unsigned char> terrain_mask_data;
int src_index = 0;
int dst_index = 1;

int sim_tex_width = 512;
int sim_tex_height = 512;

float diff_water = 0.90f;
float diff_oil = 0.45f;
float diff_acid = 0.90f;
float diff_mana = 0.60f;
float reaction_scale = 1.2f;
float time_step = 0.045f;
float ignite_threshold = 0.45f;

int brush_on = 0;
int brush_mode_erase = 0;
float brush_pos_x = 0.5f;
float brush_pos_y = 0.5f;
float brush_radius = 0.03f;
float brush_amount = 0.15f;
int brush_liquid = 0;

int is_paused = 0;
int view_mode = 0;
int contour_on = 0;
int mask_overlay_on = 1;
int current_preset = 1;
int terrain_edit_mode = 0;
int terrain_brush_active = 0;
int terrain_brush_wall = 0;

void drawFullscreenQuad();
void initGraphics();
void initState();
void resetState();
void animate();
void display();
void reshape(int width, int height);
void keyboard(unsigned char c, int x, int y);
void mouseButton(int button, int state, int x, int y);
void mouseMotion(int x, int y);
void passiveMotion(int x, int y);
void updateBrushFromMouse(int x, int y);
void createTerrainMaskTexture();
void buildTerrainMaskData(std::vector<unsigned char> &mask_data, int width, int height);
void carveCircle(std::vector<unsigned char> &mask_data, int width, int height, int cx, int cy, int radius);
void carveRect(std::vector<unsigned char> &mask_data, int width, int height, int x0, int y0, int x1, int y1);
void createSimulationTextures();
void initShaders();
void seedSimulationTextures();
void createSimulationFbo();
void runSimulationStep();
void printInputTracker(unsigned char key, const char *action_label);
void printMouseTracker(const char *action_label);
void printControls();
void applyPreset(int preset_id);
const char *getPresetName();
void uploadTerrainMaskTexture();
void stampTerrainMask(float px, float py, int paint_wall);

const int preset_calm = 0;
const int preset_volatile = 1;
const int preset_mystic = 2;

const char *
getPresetName()
{
	if(current_preset == preset_calm) return "Calm";
	if(current_preset == preset_volatile) return "Volatile";
	return "Mystic";
}

void
applyPreset(int preset_id)
{
	current_preset = preset_id;
	if(current_preset < preset_calm) current_preset = preset_calm;
	if(current_preset > preset_mystic) current_preset = preset_mystic;

	if(current_preset == preset_calm)
	{
		diff_water = 0.35f;
		diff_oil = 0.20f;
		diff_acid = 0.35f;
		diff_mana = 0.25f;
		reaction_scale = 0.45f;
		time_step = 0.020f;
		ignite_threshold = 0.60f;
	}
	else if(current_preset == preset_volatile)
	{
		diff_water = 0.90f;
		diff_oil = 0.45f;
		diff_acid = 0.90f;
		diff_mana = 0.60f;
		reaction_scale = 1.20f;
		time_step = 0.045f;
		ignite_threshold = 0.45f;
	}
	else
	{
		diff_water = 0.55f;
		diff_oil = 0.30f;
		diff_acid = 0.45f;
		diff_mana = 1.05f;
		reaction_scale = 1.35f;
		time_step = 0.030f;
		ignite_threshold = 0.52f;
	}
}

void
printInputTracker(unsigned char key, const char *action_label)
{
	if(key >= 32 && key <= 126)
	{
		fprintf(stderr, "key='%c' accepted: %s | preset=%s pause=%d view=%d liquid=%d radius=%.3f amount=%.3f react=%.2f dt=%.3f contour=%d mask=%d terrain_edit=%d\n",
			key, action_label, getPresetName(), is_paused, view_mode, brush_liquid, brush_radius, brush_amount, reaction_scale, time_step, contour_on, mask_overlay_on, terrain_edit_mode);
	}
	else
	{
		fprintf(stderr, "key=0x%02x accepted: %s | preset=%s pause=%d view=%d liquid=%d radius=%.3f amount=%.3f react=%.2f dt=%.3f contour=%d mask=%d terrain_edit=%d\n",
			(unsigned int)key, action_label, getPresetName(), is_paused, view_mode, brush_liquid, brush_radius, brush_amount, reaction_scale, time_step, contour_on, mask_overlay_on, terrain_edit_mode);
	}
}

void
printMouseTracker(const char *action_label)
{
	fprintf(stderr, "mouse: %s | brush_on=%d erase=%d terrain_edit=%d terrain_wall=%d pos=(%.3f, %.3f) liquid=%d radius=%.3f amount=%.3f\n",
		action_label, brush_on, brush_mode_erase, terrain_edit_mode, terrain_brush_wall, brush_pos_x, brush_pos_y, brush_liquid, brush_radius, brush_amount);
}

void
printControls()
{
	fprintf(stderr, "\nControls:\n");
	fprintf(stderr, "  1/2/3/4   select water/oil/acid/mana\n");
	fprintf(stderr, "  Left drag paint selected liquid | Right drag erase selected liquid\n");
	fprintf(stderr, "  g         toggle terrain edit mode\n");
	fprintf(stderr, "  terrain mode: Left drag open space | Right drag paint wall\n");
	fprintf(stderr, "  [ / ]     brush radius down/up\n");
	fprintf(stderr, "  - / =     brush amount down/up\n");
	fprintf(stderr, "  v         cycle view mode\n");
	fprintf(stderr, "  c         toggle contour\n");
	fprintf(stderr, "  m         toggle mask overlay\n");
	fprintf(stderr, "  p         pause\n");
	fprintf(stderr, "  r         reset liquids/effects/params (terrain unchanged)\n");
	fprintf(stderr, "  z / x     reaction scale down/up\n");
	fprintf(stderr, "  t / y     time step down/up\n");
	fprintf(stderr, "  5/6/7     Calm/Volatile/Mystic presets\n");
	fprintf(stderr, "  q or ESC  quit\n\n");
}

void
carveCircle(std::vector<unsigned char> &mask_data, int width, int height, int cx, int cy, int radius)
{
	int radius_sq = radius * radius;
	for(int y = cy - radius; y <= cy + radius; y++)
	{
		if(y < 0 || y >= height)
		{
			continue;
		}
		for(int x = cx - radius; x <= cx + radius; x++)
		{
			if(x < 0 || x >= width)
			{
				continue;
			}
			int dx = x - cx;
			int dy = y - cy;
			if(dx * dx + dy * dy <= radius_sq)
			{
				mask_data[y * width + x] = 0;
			}
		}
	}
}

void
carveRect(std::vector<unsigned char> &mask_data, int width, int height, int x0, int y0, int x1, int y1)
{
	if(x0 > x1)
	{
		int t = x0;
		x0 = x1;
		x1 = t;
	}
	if(y0 > y1)
	{
		int t = y0;
		y0 = y1;
		y1 = t;
	}

	if(x0 < 0) x0 = 0;
	if(y0 < 0) y0 = 0;
	if(x1 >= width) x1 = width - 1;
	if(y1 >= height) y1 = height - 1;

	for(int y = y0; y <= y1; y++)
	{
		for(int x = x0; x <= x1; x++)
		{
			mask_data[y * width + x] = 0;
		}
	}
}

void
buildTerrainMaskData(std::vector<unsigned char> &mask_data, int width, int height)
{
	mask_data.assign(width * height, 255);

	int border = (int)(0.04f * (float)width);
	carveRect(mask_data, width, height, border, border, width - 1 - border, height - 1 - border);

	int reservoir_radius = (int)(0.10f * (float)width);
	int center_radius = (int)(0.14f * (float)width);

	int left_x = (int)(0.20f * (float)width);
	int right_x = (int)(0.80f * (float)width);
	int top_y = (int)(0.80f * (float)height);
	int bottom_y = (int)(0.20f * (float)height);
	int center_x = width / 2;
	int center_y = height / 2;

	carveCircle(mask_data, width, height, left_x, top_y, reservoir_radius);
	carveCircle(mask_data, width, height, right_x, top_y, reservoir_radius);
	carveCircle(mask_data, width, height, left_x, bottom_y, reservoir_radius);
	carveCircle(mask_data, width, height, right_x, bottom_y, reservoir_radius);
	carveCircle(mask_data, width, height, center_x, center_y, center_radius);

	int channel_half = (int)(0.018f * (float)width);
	carveRect(mask_data, width, height, left_x, top_y - channel_half, center_x, top_y + channel_half);
	carveRect(mask_data, width, height, right_x, top_y - channel_half, center_x, top_y + channel_half);
	carveRect(mask_data, width, height, left_x, bottom_y - channel_half, center_x, bottom_y + channel_half);
	carveRect(mask_data, width, height, right_x, bottom_y - channel_half, center_x, bottom_y + channel_half);
	carveRect(mask_data, width, height, center_x - channel_half, bottom_y, center_x + channel_half, top_y);
}

void
createTerrainMaskTexture()
{
	buildTerrainMaskData(terrain_mask_data, sim_tex_width, sim_tex_height);

	if(terrain_mask_tex == 0)
	{
		glGenTextures(1, &terrain_mask_tex);
	}

	glBindTexture(GL_TEXTURE_2D, terrain_mask_tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, sim_tex_width, sim_tex_height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, &terrain_mask_data[0]);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void
uploadTerrainMaskTexture()
{
	if(terrain_mask_tex == 0 || terrain_mask_data.size() == 0)
	{
		return;
	}

	glBindTexture(GL_TEXTURE_2D, terrain_mask_tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, sim_tex_width, sim_tex_height, GL_LUMINANCE, GL_UNSIGNED_BYTE, &terrain_mask_data[0]);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void
stampTerrainMask(float px, float py, int paint_wall)
{
	if(terrain_mask_data.size() == 0)
	{
		return;
	}

	int cx = (int)(px * (float)(sim_tex_width - 1));
	int cy = (int)(py * (float)(sim_tex_height - 1));
	int radius = (int)(brush_radius * (float)sim_tex_width);
	if(radius < 1)
	{
		radius = 1;
	}

	int radius_sq = radius * radius;
	unsigned char mask_value = paint_wall ? 255 : 0;
	for(int y = cy - radius; y <= cy + radius; y++)
	{
		if(y < 0 || y >= sim_tex_height)
		{
			continue;
		}
		for(int x = cx - radius; x <= cx + radius; x++)
		{
			if(x < 0 || x >= sim_tex_width)
			{
				continue;
			}
			int dx = x - cx;
			int dy = y - cy;
			if(dx * dx + dy * dy <= radius_sq)
			{
				terrain_mask_data[y * sim_tex_width + x] = mask_value;
			}
		}
	}
	uploadTerrainMaskTexture();
}

void
createSimulationTextures()
{
	glGenTextures(2, liquid_tex);
	glGenTextures(2, effect_tex);

	for(int i = 0; i < 2; i++)
	{
		glBindTexture(GL_TEXTURE_2D, liquid_tex[i]);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sim_tex_width, sim_tex_height, 0, GL_RGBA, GL_FLOAT, NULL);

		glBindTexture(GL_TEXTURE_2D, effect_tex[i]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sim_tex_width, sim_tex_height, 0, GL_RGBA, GL_FLOAT, NULL);
	}

	glBindTexture(GL_TEXTURE_2D, 0);
	seedSimulationTextures();
}

void
seedSimulationTextures()
{
	std::vector<float> liquid_data(sim_tex_width * sim_tex_height * 4, 0.f);
	std::vector<float> effect_data(sim_tex_width * sim_tex_height * 4, 0.f);

	for(int i = 0; i < 2; i++)
	{
		glBindTexture(GL_TEXTURE_2D, liquid_tex[i]);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, sim_tex_width, sim_tex_height, GL_RGBA, GL_FLOAT, &liquid_data[0]);

		glBindTexture(GL_TEXTURE_2D, effect_tex[i]);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, sim_tex_width, sim_tex_height, GL_RGBA, GL_FLOAT, &effect_data[0]);
	}
	glBindTexture(GL_TEXTURE_2D, 0);
	src_index = 0;
	dst_index = 1;
}

void
createSimulationFbo()
{
	if(sim_fbo == 0)
	{
		glGenFramebuffers(1, &sim_fbo);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, sim_fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, liquid_tex[dst_index], 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, effect_tex[dst_index], 0);
	GLenum draw_buffers[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
	glDrawBuffers(2, draw_buffers);

	GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if(status != GL_FRAMEBUFFER_COMPLETE)
	{
		fprintf(stderr, "Framebuffer incomplete: 0x%x\n", status);
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void
runSimulationStep()
{
	glBindFramebuffer(GL_FRAMEBUFFER, sim_fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, liquid_tex[dst_index], 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, effect_tex[dst_index], 0);
	GLenum draw_buffers[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
	glDrawBuffers(2, draw_buffers);

	glViewport(0, 0, sim_tex_width, sim_tex_height);
	glDisable(GL_DEPTH_TEST);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0.f, 1.f, 0.f, 1.f);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glEnable(GL_TEXTURE_2D);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, liquid_tex[src_index]);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, effect_tex[src_index]);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, terrain_mask_tex);

	update_prog.Use();
	update_prog.SetUniformVariable((char *)"uLiquidTex", 0);
	update_prog.SetUniformVariable((char *)"uEffectTex", 1);
	update_prog.SetUniformVariable((char *)"uMaskTex", 2);
	update_prog.SetUniformVariable((char *)"uTexel", 1.f / (float)sim_tex_width, 1.f / (float)sim_tex_height);
	update_prog.SetUniformVariable((char *)"uDt", time_step);
	update_prog.SetUniformVariable((char *)"uDiffWater", diff_water);
	update_prog.SetUniformVariable((char *)"uDiffOil", diff_oil);
	update_prog.SetUniformVariable((char *)"uDiffAcid", diff_acid);
	update_prog.SetUniformVariable((char *)"uDiffMana", diff_mana);
	update_prog.SetUniformVariable((char *)"uReactScale", reaction_scale);
	update_prog.SetUniformVariable((char *)"uIgniteThreshold", ignite_threshold);
	update_prog.SetUniformVariable((char *)"uBrushPos", brush_pos_x, brush_pos_y);
	update_prog.SetUniformVariable((char *)"uBrushRadius", brush_radius);
	update_prog.SetUniformVariable((char *)"uBrushOn", terrain_edit_mode ? 0 : brush_on);
	update_prog.SetUniformVariable((char *)"uBrushLiquid", brush_liquid);
	update_prog.SetUniformVariable((char *)"uBrushAmount", brush_mode_erase ? -brush_amount : brush_amount);

	drawFullscreenQuad();
	update_prog.UnUse();

	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	int temp = src_index;
	src_index = dst_index;
	dst_index = temp;
}

void
initShaders()
{
	update_prog.Init();
	if(!update_prog.Create((char *)"alchemy_sim.vert", (char *)"alchemy_update.frag"))
	{
		fprintf(stderr, "Cannot create update shader program\n");
	}

	display_prog.Init();
	if(!display_prog.Create((char *)"alchemy_sim.vert", (char *)"alchemy_display.frag"))
	{
		fprintf(stderr, "Cannot create display shader program\n");
	}
}

void
drawFullscreenQuad()
{
	glBegin(GL_QUADS);
	glTexCoord2f(0.f, 0.f);
	glVertex2f(0.f, 0.f);
	glTexCoord2f(1.f, 0.f);
	glVertex2f(1.f, 0.f);
	glTexCoord2f(1.f, 1.f);
	glVertex2f(1.f, 1.f);
	glTexCoord2f(0.f, 1.f);
	glVertex2f(0.f, 1.f);
	glEnd();
}

void
initState()
{
	src_index = 0;
	dst_index = 1;
	is_paused = 0;
	view_mode = 0;
	contour_on = 0;
	brush_on = 0;
	brush_mode_erase = 0;
	brush_pos_x = 0.5f;
	brush_pos_y = 0.5f;
	brush_radius = 0.03f;
	brush_amount = 0.15f;
	brush_liquid = 0;
	mask_overlay_on = 1;
	terrain_edit_mode = 0;
	terrain_brush_active = 0;
	terrain_brush_wall = 0;
	applyPreset(current_preset);
}

void
resetState()
{
	initState();
	seedSimulationTextures();
}

void
display()
{
	glViewport(0, 0, window_width, window_height);
	glDisable(GL_DEPTH_TEST);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0.f, 1.f, 0.f, 1.f);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	float base = 0.08f;
	if(view_mode == 1)
	{
		base = 0.12f;
	}
	if(view_mode == 2)
	{
		base = 0.16f;
	}

	glClearColor(base, base, base, 1.f);
	glClear(GL_COLOR_BUFFER_BIT);

	if(!is_paused)
	{
		runSimulationStep();
		glViewport(0, 0, window_width, window_height);
	}

	glEnable(GL_TEXTURE_2D);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, liquid_tex[src_index]);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, effect_tex[src_index]);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, terrain_mask_tex);

	display_prog.Use();
	display_prog.SetUniformVariable((char *)"uLiquidTex", 0);
	display_prog.SetUniformVariable((char *)"uEffectTex", 1);
	display_prog.SetUniformVariable((char *)"uMaskTex", 2);
	display_prog.SetUniformVariable((char *)"uViewMode", view_mode);
	display_prog.SetUniformVariable((char *)"uContourOn", contour_on);
	display_prog.SetUniformVariable((char *)"uMaskOverlayOn", mask_overlay_on);

	glColor3f(1.f, 1.f, 1.f);
	drawFullscreenQuad();
	display_prog.UnUse();

	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);

	glPointSize(6.f);
	glBegin(GL_POINTS);
	if(terrain_edit_mode)
	{
		if(terrain_brush_wall)
		{
			glColor3f(1.f, 0.85f, 0.20f);
		}
		else
		{
			glColor3f(0.20f, 1.f, 0.30f);
		}
	}
	else if(brush_mode_erase)
	{
		glColor3f(1.f, 0.35f, 0.35f);
	}
	else
	{
		glColor3f(0.35f, 0.85f, 1.f);
	}
	glVertex2f(brush_pos_x, brush_pos_y);
	glEnd();

	glutSwapBuffers();
	glFlush();
}

void
animate()
{
	glutSetWindow(main_window);
	glutPostRedisplay();
}

void
reshape(int width, int height)
{
	window_width = width;
	window_height = height;
	glutPostRedisplay();
}

void
updateBrushFromMouse(int x, int y)
{
	if(window_width <= 1 || window_height <= 1)
	{
		return;
	}

	float px = (float)x / (float)(window_width - 1);
	float py = 1.f - (float)y / (float)(window_height - 1);

	if(px < 0.f) px = 0.f;
	if(px > 1.f) px = 1.f;
	if(py < 0.f) py = 0.f;
	if(py > 1.f) py = 1.f;

	brush_pos_x = px;
	brush_pos_y = py;
}

void
mouseMotion(int x, int y)
{
	updateBrushFromMouse(x, y);
	if(terrain_edit_mode && terrain_brush_active)
	{
		stampTerrainMask(brush_pos_x, brush_pos_y, terrain_brush_wall);
	}
	glutPostRedisplay();
}

void
passiveMotion(int x, int y)
{
	updateBrushFromMouse(x, y);
	glutPostRedisplay();
}

void
mouseButton(int button, int state, int x, int y)
{
	updateBrushFromMouse(x, y);

	if(terrain_edit_mode)
	{
		brush_on = 0;
		brush_mode_erase = 0;
		if(button == GLUT_LEFT_BUTTON)
		{
			if(state == GLUT_DOWN)
			{
				terrain_brush_active = 1;
				terrain_brush_wall = 0;
				stampTerrainMask(brush_pos_x, brush_pos_y, terrain_brush_wall);
				printMouseTracker("left_down terrain open");
			}
			else
			{
				terrain_brush_active = 0;
				printMouseTracker("left_up terrain");
			}
		}
		else if(button == GLUT_RIGHT_BUTTON)
		{
			if(state == GLUT_DOWN)
			{
				terrain_brush_active = 1;
				terrain_brush_wall = 1;
				stampTerrainMask(brush_pos_x, brush_pos_y, terrain_brush_wall);
				printMouseTracker("right_down terrain wall");
			}
			else
			{
				terrain_brush_active = 0;
				printMouseTracker("right_up terrain");
			}
		}
		glutPostRedisplay();
		return;
	}

	if(button == GLUT_LEFT_BUTTON)
	{
		if(state == GLUT_DOWN)
		{
			brush_on = 1;
			brush_mode_erase = 0;
			printMouseTracker("left_down paint");
		}
		else
		{
			brush_on = 0;
			printMouseTracker("left_up");
		}
	}
	else if(button == GLUT_RIGHT_BUTTON)
	{
		if(state == GLUT_DOWN)
		{
			brush_on = 1;
			brush_mode_erase = 1;
			printMouseTracker("right_down erase");
		}
		else
			{
				brush_on = 0;
				brush_mode_erase = 0;
				printMouseTracker("right_up");
			}
		}

	glutPostRedisplay();
}

void
keyboard(unsigned char c, int, int)
{
	const char *action_label = NULL;
	switch(c)
	{
		case '1':
		case '2':
		case '3':
		case '4':
			brush_liquid = (int)(c - '1');
			action_label = "select liquid";
			break;

		case '[':
			brush_radius -= 0.005f;
			if(brush_radius < 0.005f) brush_radius = 0.005f;
			action_label = "brush radius down";
			break;
		case ']':
			brush_radius += 0.005f;
			if(brush_radius > 0.35f) brush_radius = 0.35f;
			action_label = "brush radius up";
			break;

		case '-':
			brush_amount -= 0.01f;
			if(brush_amount < 0.01f) brush_amount = 0.01f;
			action_label = "brush amount down";
			break;
		case '=':
			brush_amount += 0.01f;
			if(brush_amount > 1.f) brush_amount = 1.f;
			action_label = "brush amount up";
			break;

		case 'v':
		case 'V':
			view_mode = (view_mode + 1) % 3;
			action_label = "cycle view mode";
			break;
		case 'c':
		case 'C':
			contour_on = !contour_on;
			action_label = "toggle contour";
			break;
			case 'm':
			case 'M':
				mask_overlay_on = !mask_overlay_on;
				action_label = "toggle mask overlay";
				break;
			case 'g':
			case 'G':
				terrain_edit_mode = !terrain_edit_mode;
				terrain_brush_active = 0;
				brush_on = 0;
				brush_mode_erase = 0;
				action_label = "toggle terrain edit mode";
				break;
			case 'p':
			case 'P':
				is_paused = !is_paused;
			action_label = "toggle pause";
			break;

			case 'r':
			case 'R':
				resetState();
				action_label = "reset liquids/effects (terrain unchanged)";
				break;

		case 'z':
			reaction_scale -= 0.05f;
			if(reaction_scale < 0.f) reaction_scale = 0.f;
			action_label = "reaction scale down";
			break;
		case 'x':
			reaction_scale += 0.05f;
			if(reaction_scale > 8.f) reaction_scale = 8.f;
			action_label = "reaction scale up";
			break;

		case 't':
			time_step -= 0.001f;
			if(time_step < 0.001f) time_step = 0.001f;
			action_label = "time step down";
			break;
		case 'y':
			time_step += 0.001f;
			if(time_step > 0.10f) time_step = 0.10f;
			action_label = "time step up";
			break;
		case '5':
			applyPreset(preset_calm);
			action_label = "preset calm";
			break;
		case '6':
			applyPreset(preset_volatile);
			action_label = "preset volatile";
			break;
		case '7':
			applyPreset(preset_mystic);
			action_label = "preset mystic";
			break;

		case 'q':
		case 'Q':
		case escape_key:
			printInputTracker(c, "quit");
			glutSetWindow(main_window);
			glFinish();
			glutDestroyWindow(main_window);
			exit(0);
			break;
		default:
			fprintf(stderr, "key='%c' ignored\n", c);
			break;
	}

	if(action_label != NULL)
	{
		printInputTracker(c, action_label);
	}

	glutPostRedisplay();
}

void
initGraphics()
{
	glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
	glutInitWindowPosition(100, 100);
	glutInitWindowSize(init_window_size, init_window_size);

	main_window = glutCreateWindow(window_title);
	glutSetWindowTitle(window_title);

	glClearColor(0.f, 0.f, 0.f, 1.f);
#ifndef __APPLE__
	glewInit();
#endif
	createTerrainMaskTexture();
	createSimulationTextures();
	createSimulationFbo();
	initShaders();
	printControls();

	glutSetWindow(main_window);
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutKeyboardFunc(keyboard);
	glutMouseFunc(mouseButton);
	glutMotionFunc(mouseMotion);
	glutPassiveMotionFunc(passiveMotion);
	glutIdleFunc(animate);
}

int
main(int argc, char *argv[])
{
	glutInit(&argc, argv);

	initGraphics();
	initState();

	glutMainLoop();
	return 0;
}

#include "glslprogram.cpp"
