#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define PI 3.14159265358979323846f

float angle    = 0.0f;
float simSpeed = 0.5f;

float camZ    = 45.0f;
float rotateX = 20.0f, rotateY = 0.0f;

int isDragging = 0, lastMX = 0, lastMY = 0;

typedef struct {
    char  *name;
    float  distance, radius, speed;
    float  r, g, b;
    float  ringInner, ringOuter;
    int    hasMoon;
} Planet;

Planet planets[] = {
    {"Mercury",  4,  0.30f, 4.0f,  0.60f,0.60f,0.60f,  0,   0,    0},
    {"Venus",    6,  0.50f, 3.0f,  0.90f,0.75f,0.40f,  0,   0,    0},
    {"Earth",    8,  0.80f, 2.0f,  0.20f,0.50f,1.00f,  0,   0,    1},
    {"Mars",    10,  0.50f, 1.5f,  0.80f,0.20f,0.10f,  0,   0,    0},
    {"Jupiter", 13,  1.20f, 1.0f,  0.90f,0.70f,0.50f,  0,   0,    0},
    {"Saturn",  17,  1.00f, 0.8f,  0.95f,0.90f,0.60f, 1.5f,2.5f,  0},
    {"Uranus",  20,  0.80f, 0.6f,  0.60f,0.90f,1.00f,  0,   0,    0},
    {"Neptune", 23,  0.70f, 0.5f,  0.30f,0.40f,1.00f,  0,   0,    0},
};
#define NUM_PLANETS 8

#define NUM_STARS 500
typedef struct { float x,y,z, bright, size; int tint; } Star;
Star stars[NUM_STARS];

#define NUM_NEBULA 18
typedef struct { float x,y,z, r,g,b, radius; } Nebula;
Nebula nebulas[NUM_NEBULA];

void initBackground() {
    srand((unsigned)time(NULL));
    for (int i = 0; i < NUM_STARS; i++) {
        stars[i].x      = ((float)rand()/RAND_MAX - 0.5f) * 220.0f;
        stars[i].y      = ((float)rand()/RAND_MAX - 0.5f) * 220.0f;
        stars[i].z      = ((float)rand()/RAND_MAX - 0.5f) * 220.0f;
        stars[i].bright = 0.4f + 0.6f*((float)rand()/RAND_MAX);
        stars[i].size   = 0.5f + 1.5f*((float)rand()/RAND_MAX);
        stars[i].tint   = rand() % 4;
    }
    float nebColors[6][3] = {
        {0.4f,0.1f,0.8f}, {0.1f,0.3f,0.9f},
        {0.8f,0.2f,0.1f}, {0.1f,0.6f,0.5f},
        {0.7f,0.4f,0.1f}, {0.2f,0.7f,0.3f},
    };
    for (int i = 0; i < NUM_NEBULA; i++) {
        float theta = ((float)rand()/RAND_MAX) * 2*PI;
        float phi   = ((float)rand()/RAND_MAX) * PI;
        float dist  = 60.0f + ((float)rand()/RAND_MAX)*50.0f;
        nebulas[i].x = dist*sinf(phi)*cosf(theta);
        nebulas[i].y = dist*sinf(phi)*sinf(theta);
        nebulas[i].z = dist*cosf(phi);
        int ci = rand()%6;
        nebulas[i].r = nebColors[ci][0];
        nebulas[i].g = nebColors[ci][1];
        nebulas[i].b = nebColors[ci][2];
        nebulas[i].radius = 6.0f + ((float)rand()/RAND_MAX)*14.0f;
    }
}

void drawBackground() {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = 0; i < NUM_NEBULA; i++) {
        Nebula *n = &nebulas[i];
        for (int j = 3; j >= 1; j--) {
            glColor4f(n->r, n->g, n->b, 0.04f * j);
            glPushMatrix();
            glTranslatef(n->x, n->y, n->z);
            glutSolidSphere(n->radius * (4-j) / 3.0f, 10, 10);
            glPopMatrix();
        }
    }
    for (int i = 0; i < NUM_STARS; i++) {
        Star *s = &stars[i];
        glPointSize(s->size);
        glBegin(GL_POINTS);
        switch(s->tint) {
            case 0: glColor4f(s->bright*0.8f, s->bright*0.9f, s->bright,       1); break;
            case 1: glColor4f(s->bright,      s->bright*0.95f,s->bright*0.7f,  1); break;
            case 2: glColor4f(s->bright,      s->bright*0.7f, s->bright*0.6f,  1); break;
            default:glColor4f(s->bright,      s->bright,      s->bright,        1); break;
        }
        glVertex3f(s->x, s->y, s->z);
        glEnd();
    }
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawText(float x, float y, float z, char *str) {
    glRasterPos3f(x, y, z);
    for (int i = 0; str[i]; i++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, str[i]);
}




void drawMidpointOrbit(float radius) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(1.0f, 1.0f, 1.0f, 0.8f);
    glPointSize(1.5f);

    float x = radius;
    float z = 0;
    float p = 1 - radius;

    glBegin(GL_POINTS);
    while (x >= z) {
        glVertex3f( x, 0,  z);
        glVertex3f( z, 0,  x);
        glVertex3f(-z, 0,  x);
        glVertex3f(-x, 0,  z);
        glVertex3f(-x, 0, -z);
        glVertex3f(-z, 0, -x);
        glVertex3f( z, 0, -x);
        glVertex3f( x, 0, -z);

        z += 0.051f;
        if (p < 0) {
            p += 2 * z + 1;
        } else {
            x -= 0.05f;
            p += 2 * (z - x) + 1;
        }
    }
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawRing(float inner, float outer) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int j = 0; j <= 8; j++) {
        float rr    = inner + (outer - inner) * j / 8.0f;
        float alpha = 0.55f - 0.05f * fabsf((float)j - 4);
        glColor4f(0.95f, 0.88f, 0.55f, alpha);
        glLineWidth(1.2f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 120; i++) {
            float a = i * 2*PI / 120.0f;
            glVertex3f(rr*cosf(a), 0, rr*sinf(a));
        }
        glEnd();
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawDDALine(float x1, float y1, float z1,
                 float x2, float y2, float z2)
{
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float dx = x2 - x1;
    float dy = y2 - y1;
    float dz = z2 - z1;

    float steps = fabsf(dx);
    if (fabsf(dy) > steps) steps = fabsf(dy);
    if (fabsf(dz) > steps) steps = fabsf(dz);

    if (steps == 0.0f) return;

    float xInc = dx / steps;
    float yInc = dy / steps;
    float zInc = dz / steps;

    float x = x1, y = y1, z = z1;
    int   N = (int)steps;

    glLineWidth(1.8f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= N; i++) {
        float t = (float)i / (float)N;
        glColor4f(1.0f - 0.5f*t, 0.85f - 0.45f*t, 0.10f + 0.70f*t, 0.90f - 0.30f*t);
        glVertex3f(x, y, z);
        x += xInc; y += yInc; z += zInc;
    }
    glEnd();

    x = x1; y = y1; z = z1;
    glPointSize(3.2f);
    glBegin(GL_POINTS);
    for (int i = 0; i <= N; i++) {
        float t = (float)i / (float)N;
        glColor4f(1.0f - 0.5f*t, 0.85f - 0.45f*t, 0.10f + 0.70f*t, 1.0f);
        glVertex3f(x, y, z);
        x += xInc; y += yInc; z += zInc;
    }
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawPlanet(Planet *p) {
    float a  = fmodf(angle * p->speed, 360.0f) * PI / 180.0f;
    float px = p->distance * cosf(a);
    float pz = p->distance * sinf(a);

    glPushMatrix();
    glTranslatef(px, 0, pz);

    GLfloat mat_spec[] = {0.35f,0.35f,0.35f,1};
    GLfloat mat_shin[] = {28.0f};
    glMaterialfv(GL_FRONT, GL_SPECULAR,  mat_spec);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shin);

    glColor3f(p->r, p->g, p->b);
    glutSolidSphere(p->radius, 40, 40);

    GLfloat no_spec[] = {0,0,0,1};
    glMaterialfv(GL_FRONT, GL_SPECULAR, no_spec);

    if (p->ringInner > 0)
        drawRing(p->ringInner, p->ringOuter);

    glDisable(GL_LIGHTING);
    glColor3f(1,1,1);
    drawText(0, p->radius + 0.5f, 0, p->name);
    glEnable(GL_LIGHTING);

    if (p->hasMoon) {
        float ma = fmodf(angle * 5.0f, 360.0f) * PI / 180.0f;
        glPushMatrix();
        glTranslatef(1.2f*cosf(ma), 0, 1.2f*sinf(ma));
        glColor3f(0.75f,0.75f,0.75f);
        glutSolidSphere(0.15f, 20, 20);
        glDisable(GL_LIGHTING);
        glColor3f(0.9f,0.9f,0.9f);
        drawText(0, 0.35f, 0, "Moon");
        glEnable(GL_LIGHTING);
        glPopMatrix();
    }

    glPopMatrix();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    glTranslatef(0, 0, -camZ);
    glRotatef(rotateX, 1, 0, 0);
    glRotatef(rotateY, 0, 1, 0);

    drawBackground();

    GLfloat lpos[]  = {0,0,0,1};
    GLfloat ldiff[] = {1.0f,0.95f,0.8f,1};
    GLfloat lspec[] = {1.0f,0.95f,0.8f,1};
    glLightfv(GL_LIGHT0, GL_POSITION, lpos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  ldiff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lspec);

    GLfloat emission[]    = {1.0f,0.85f,0.2f,1};
    GLfloat no_emission[] = {0,0,0,1};
    glMaterialfv(GL_FRONT, GL_EMISSION, emission);
    glColor3f(1, 0.95f, 0.35f);
    glutSolidSphere(2.0f, 50, 50);
    glMaterialfv(GL_FRONT, GL_EMISSION, no_emission);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f,0.75f,0.0f,0.10f); glutSolidSphere(2.5f,80,80);
    glColor4f(1.0f,0.55f,0.0f,0.05f); glutSolidSphere(3.0f,80,80);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);


    for (int i = 0; i < NUM_PLANETS; i++) {
        drawMidpointOrbit(planets[i].distance);
        drawPlanet(&planets[i]);
    }

    {
        Planet *saturn = &planets[5];
        float sa = fmodf(angle * saturn->speed, 360.0f) * PI / 180.0f;
        float sx = saturn->distance * cosf(sa);
        float sz = saturn->distance * sinf(sa);
        drawDDALine(0.0f, 0.0f, 0.0f, sx, 0.0f, sz);
    }


    glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity();
    int vp[4]; glGetIntegerv(GL_VIEWPORT, vp);
    gluOrtho2D(0, vp[2], 0, vp[3]);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();
    char hud[256];
    sprintf(hud, "Orbits: Midpoint Algorithm | Line: DDA | Speed: %.1fx | Zoom: %.0f%%",
            simSpeed*2.0f, (45.0f/camZ)*100.0f);
    glColor3f(0.8f, 0.8f, 0.8f);
    glRasterPos2i(10, 10);
    for (int i = 0; hud[i]; i++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, hud[i]);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);

    glutSwapBuffers();
}

void update(int v) {
    angle += simSpeed;
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void specialKeys(int key, int x, int y) {
    if (key==GLUT_KEY_LEFT)  rotateY -= 3;
    if (key==GLUT_KEY_RIGHT) rotateY += 3;
    if (key==GLUT_KEY_UP)    rotateX -= 3;
    if (key==GLUT_KEY_DOWN)  rotateX += 3;
    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y) {
    if (key=='+'||key=='=') camZ -= 2;
    if (key=='-')           camZ += 2;
    if (key=='s'||key=='S') simSpeed = fmaxf(0.05f, simSpeed - 0.1f);
    if (key=='f'||key=='F') simSpeed = fminf(5.0f,  simSpeed + 0.1f);
    if (key=='r'||key=='R') { rotateX=20; rotateY=0; camZ=45; }
    if (key==27)            exit(0);
    if (camZ < 5)   camZ = 5;
    if (camZ > 110) camZ = 110;
    glutPostRedisplay();
}

void mouseButton(int btn, int state, int x, int y) {
    if (btn==GLUT_LEFT_BUTTON) {
        isDragging=(state==GLUT_DOWN); lastMX=x; lastMY=y;
    }
    if (btn==3) { camZ-=1.5f; if(camZ<5)   camZ=5;   glutPostRedisplay(); }
    if (btn==4) { camZ+=1.5f; if(camZ>110) camZ=110; glutPostRedisplay(); }
}

void mouseMotion(int x, int y) {
    if (isDragging) {
        rotateY += (x-lastMX)*0.4f;
        rotateX += (y-lastMY)*0.4f;
        lastMX=x; lastMY=y;
        glutPostRedisplay();
    }
}

void reshape(int w, int h) {
    if (h==0) h=1;
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(60.0,(float)w/h,0.5,600.0);
    glMatrixMode(GL_MODELVIEW);
}

void init() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
    GLfloat amb[] = {0.04f,0.04f,0.04f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glClearColor(0,0,0.02f,1);
    initBackground();
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(1000,680);
    glutCreateWindow("Solar System");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(0,update,0);
    glutMainLoop();
    return 0;
}
