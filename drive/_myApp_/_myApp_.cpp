// sb6.h 헤더 파일을 포함시킨다.
#include <sb7.h>
#include <vmath.h>
#include <shader.h>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "Model.h"
#include "Camera.h"
#include "rotate.h"
// sb6::application을 상속받는다.
class my_application : public sb7::application
{
public:
	// 쉐이더 컴파일한다.
	GLuint compile_shader(const char* vs_file, const char* fs_file)
	{
		// 버텍스 쉐이더를 생성하고 컴파일한다.
		GLuint vertex_shader = sb7::shader::load(vs_file, GL_VERTEX_SHADER);

		// 프래그먼트 쉐이더를 생성하고 컴파일한다.
		GLuint fragment_shader = sb7::shader::load(fs_file, GL_FRAGMENT_SHADER);

		// 프로그램을 생성하고 쉐이더를 Attach시키고 링크한다.
		GLuint program = glCreateProgram();
		glAttachShader(program, vertex_shader);
		glAttachShader(program, fragment_shader);
		glLinkProgram(program);

		// 이제 프로그램이 쉐이더를 소유하므로 쉐이더를 삭제한다.
		glDeleteShader(vertex_shader);
		glDeleteShader(fragment_shader);

		return program;
	}

	void load_texture(GLuint textureID, char const* filename, GLenum glColorFormat = GL_RGB, GLenum inputColorFormat = GL_RGB)
	{
		// 텍스처 객체 만들고 바인딩		
		glBindTexture(GL_TEXTURE_2D, textureID);

		// 텍스처 이미지 로드하기
		int width, height, nrChannels;
		unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);

		if (data) {
			glTexImage2D(GL_TEXTURE_2D, 0, glColorFormat, width, height, 0, inputColorFormat, GL_UNSIGNED_BYTE, data);
			glGenerateMipmap(GL_TEXTURE_2D);
		}
		stbi_image_free(data);

		// 텍스처 샘플링/필터링 설정
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	// 애플리케이션 초기화 수행한다.
	virtual void startup()
	{
		glEnable(GL_MULTISAMPLE);

		// 클래스 내부 변수 초기화
		initValues();
		
		// 쉐이더 프로그램 컴파일 및 연결
		shader_program = compile_shader("multiple_lights_vs.glsl", "multiple_lights_fs.glsl");
		shader_program_screen = compile_shader("screen_filtering_vs.glsl", "screen_filtering_fs.glsl");

		shader_programs[1] = compile_shader("basic_lighting_vs.glsl", "basic_lighting_fs.glsl");
		shader_programs[2] = compile_shader("simple_color_vs.glsl", "simple_color_fs.glsl");
		stbi_set_flip_vertically_on_load(true);

		// VAO, VBO, EBO, texture 생성
		glGenVertexArrays(3, VAOs);
		glGenBuffers(3, VBOs);
		glGenBuffers(2, EBOs);
		glGenTextures(4, textures);
		// 첫 번째 객체 정의 : OBJ 모델  --------------------------------------------------
		objModel.init();
		//objModel.setupMesh(36, box_positions, box_texCoords, box_normals);
		//objModel.loadDiffuseMap("../../src/_myApp_/container2.png");
		//objModel.loadSpecularMap("../../src/_myApp_/container2_specular.png");
		//objModel.loadOBJ("../../src/_myApp_/suzanne.obj");
		//objModel.defaultDiffuse = vmath::vec3(1.0f, 0.0f, 0.0f);
		objModel.loadOBJ("obj/BMW_M3_GTR.obj");
		// 두 번째 객체 정의 : 피라미드 --------------------------------------------------
		// 피라미드 점들의 위치와 컬러, 텍스처 좌표를 정의한다.
		GLfloat pyramid_vertices[] = {
			1.0f, 0.0f, -1.0f,    // 우측 상단
			-1.0f, 0.0f, -1.0f,   // 좌측 상단
			-1.0f, 0.0f, 1.0f,    // 좌측 하단
			1.0f, 0.0f, 1.0f,     // 우측 하단
			0.0f, 1.0f, 0.0f,      // 상단 꼭지점
			0.0f, -1.0f, 0.0f,      // 하단 꼭지점
		};

		// 삼각형으로 그릴 인덱스를 정의한다.
		GLuint pyramid_indices[] = {
			4, 0, 1,
			4, 1, 2,
			4, 2, 3,
			4, 3, 0,

			5, 1, 0,
			5, 2, 1,
			5, 3, 2,
			5, 0, 3,
		};

		pyramidModel.init();
		pyramidModel.setupMesh(6, pyramid_vertices);
		pyramidModel.setupIndices(24, pyramid_indices);
		

		//  Post-processing용 스크린 정의 --------------------------------------------------
		float sL = 0.3f, sR = 0.8f, sT = 0.8f, sB = 0.3f;
		GLfloat screenVertices[] = {
			//NDC xy좌표 //텍스처 UV
			sL, sT, 0.0f, 1.0f,
			sL, sB, 0.0f, 0.0f,
			sR, sB, 1.f, 0.0f,

			sL, sT, 0.0f, 1.0f,
			sR, sB, 1.0f, 0.0f,
			sR, sT, 1.f, 1.0f,

		};
		glGenVertexArrays(1, &VAO_screen);
		glGenBuffers(1, &VBO_screen);
		glBindVertexArray(VAO_screen);
		glBindBuffer(GL_ARRAY_BUFFER, VBO_screen);

		glBufferData(GL_ARRAY_BUFFER, sizeof(screenVertices), screenVertices, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);

		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		float sL2 = -0.8f, sR2 = -0.3f, sT2 = 0.8f, sB2 = 0.3f;

		// 두 번째 스크린 정의
		GLfloat screenVertices2[] = {
			// NDC xy좌표 // 텍스처 UV
			sL2, sT2, 0.0f, 1.0f,
			sL2, sB2, 0.0f, 0.0f,
			sR2, sB2, 1.f, 0.0f,

			sL2, sT2, 0.0f, 1.0f,
			sR2, sB2, 1.0f, 0.0f,
			sR2, sT2, 1.f, 1.0f,
		};

		// 두 번째 스크린 VAO, VBO 생성 및 초기화
		glGenVertexArrays(1, &VAO_screen2);
		glGenBuffers(1, &VBO_screen2);
		glBindVertexArray(VAO_screen2);
		glBindBuffer(GL_ARRAY_BUFFER, VBO_screen2);
		glBufferData(GL_ARRAY_BUFFER, sizeof(screenVertices2), screenVertices2, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);


		// 첫 번째 객체 정의 : 바닥 --------------------------------------------------
		glBindVertexArray(VAOs[0]);
		// 바닥 점들의 위치와 컬러, 텍스처 좌표를 정의한다.
		float floor_s = 3.0f, floor_t = 3.0f;
		GLfloat floor_vertices[] = {
			1.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, floor_s, floor_t,  // 우측 상단
			-1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, floor_t,  // 좌측 상단
			-1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,   // 좌측 하단
			1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, floor_s, 0.0f   // 우측 하단
		};

		// 삼각형으로 그릴 인덱스를 정의한다.
		GLuint floor_indices[] = {
			0, 1, 2,	// 첫번째 삼각형
			0, 2, 3		// 두번째 삼각형
		};

		// VBO를 생성하여 vertices 값들을 복사
		glBindBuffer(GL_ARRAY_BUFFER, VBOs[0]);
		glBufferData(GL_ARRAY_BUFFER, sizeof(floor_vertices), floor_vertices, GL_STATIC_DRAW);

		// VBO를 나누어서 각 버텍스 속성으로 연결
		// 위치 속성 (location = 0)
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		// 컬러 속성 (location = 1)
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
		glEnableVertexAttribArray(1);
		// 텍스처 좌표 속성 (location = 2)
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
		glEnableVertexAttribArray(2);

		// EBO를 생성하고 indices 값들을 복사
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOs[0]);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(floor_indices), floor_indices, GL_STATIC_DRAW);

		// VBO 및 버텍스 속성을 다 했으니 VBO와 VAO를 unbind한다.
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

		// 텍스처 객체 만들고 바인딩			
		glBindTexture(GL_TEXTURE_2D, textures[0]);
		
		// 텍스처 이미지 로드하기
		load_texture(textures[0], "wall.png", GL_RGB, GL_RGBA);
		// 두 번째 객체 정의 : 박스 --------------------------------------------------
		glBindVertexArray(VAOs[1]);
		// 박스 점들의 위치와 컬러, 텍스처 좌표를 정의한다.
		float box_s = 1.0f, box_t = 1.0f;
		GLfloat box_vertices[] = {
			// 뒷면
			-0.25f, 0.5f, -0.25f, 1.0f, 0.0f, 0.0f,		box_s, box_t,	0.0f, 0.0f, -1.0f,
			0.25f, 0.0f, -0.25f, 1.0f, 0.0f, 0.0f,		0.0f, 0.0f,		0.0f, 0.0f, -1.0f,
			-0.25f, 0.0f, -0.25f, 1.0f, 0.0f, 0.0f,		box_s, 0.0f,	0.0f, 0.0f, -1.0f,

			0.25f, 0.0f, -0.25f, 1.0f, 0.0f, 0.0f,		0.0f, 0.0f,		0.0f, 0.0f, -1.0f,
			-0.25f, 0.5f, -0.25f, 1.0f, 0.0f, 0.0f,		box_s, box_t,	0.0f, 0.0f, -1.0f,
			0.25f, 0.5f, -0.25f, 1.0f, 0.0f, 0.0f,		0.0f, box_t,	0.0f, 0.0f, -1.0f,
			// 우측면
			0.25f, 0.0f, -0.25f, 0.0f, 1.0f, 0.0f,		box_s, 0.0f,	1.0f, 0.0f, 0.0f,
			0.25f, 0.5f, -0.25f, 0.0f, 1.0f, 0.0f,		box_s, box_t,	1.0f, 0.0f, 0.0f,
			0.25f, 0.0f, 0.25f, 0.0f, 1.0f, 0.0f,		0.0f, 0.0f,		1.0f, 0.0f, 0.0f,

			0.25f, 0.0f, 0.25f, 0.0f, 1.0f, 0.0f,		0.0f, 0.0f,		1.0f, 0.0f, 0.0f,
			0.25f, 0.5f, -0.25f, 0.0f, 1.0f, 0.0f,		box_s, box_t,	1.0f, 0.0f, 0.0f,
			0.25f, 0.5f, 0.25f, 0.0f, 1.0f, 0.0f,		0.0f, box_t,	1.0f, 0.0f, 0.0f,
			// 정면
			0.25f, 0.0f, 0.25f, 0.0f, 0.0f, 1.0f,		box_s, 0.0f,	0.0f, 0.0f, 1.0f,
			0.25f, 0.5f, 0.25f, 0.0f, 0.0f, 1.0f,		box_s, box_t,	0.0f, 0.0f, 1.0f,
			-0.25f, 0.0f, 0.25f, 0.0f, 0.0f, 1.0f,		0.0f, 0.0f,		0.0f, 0.0f, 1.0f,

			-0.25f, 0.0f, 0.25f, 0.0f, 0.0f, 1.0f,		0.0f, 0.0f,		0.0f, 0.0f, 1.0f,
			0.25f, 0.5f, 0.25f, 0.0f, 0.0f, 1.0f,		box_s, box_t,	0.0f, 0.0f, 1.0f,
			-0.25f, 0.5f, 0.25f, 0.0f, 0.0f, 1.0f,		0.0f, box_t,	0.0f, 0.0f, 1.0f,
			// 좌측면
			-0.25f, 0.0f, 0.25f, 1.0f, 0.0f, 1.0f,		box_s, 0.0f,	-1.0f, 0.0f, 0.0f,
			-0.25f, 0.5f, 0.25f, 1.0f, 0.0f, 1.0f,		box_s, box_t,	-1.0f, 0.0f, 0.0f,
			-0.25f, 0.0f, -0.25f, 1.0f, 0.0f, 1.0f,		0.0f, 0.0f,		-1.0f, 0.0f, 0.0f,

			-0.25f, 0.0f, -0.25f, 1.0f, 0.0f, 1.0f,		0.0f, 0.0f,		-1.0f, 0.0f, 0.0f,
			-0.25f, 0.5f, 0.25f, 1.0f, 0.0f, 1.0f,		box_s, box_t,	-1.0f, 0.0f, 0.0f,
			-0.25f, 0.5f, -0.25f, 1.0f, 0.0f, 1.0f,		0.0f, box_t,	-1.0f, 0.0f, 0.0f,
			// 바닥면
			-0.25f, 0.0f, 0.25f, 1.0f, 1.0f, 0.0f,		box_s, 0.0f,	0.0f, -1.0f, 0.0f,
			0.25f, 0.0f, -0.25f, 1.0f, 1.0f, 0.0f,		0.0f, box_t,	0.0f, -1.0f, 0.0f,
			0.25f, 0.0f, 0.25f, 1.0f, 1.0f, 0.0f,		0.0f, 0.0f,		0.0f, -1.0f, 0.0f,

			0.25f, 0.0f, -0.25f, 1.0f, 1.0f, 0.0f,		0.0f, box_t,	0.0f, -1.0f, 0.0f,
			-0.25f, 0.0f, 0.25f, 1.0f, 1.0f, 0.0f,		box_s, 0.0,		0.0f, -1.0f, 0.0f,
			-0.25f, 0.0f, -0.25f, 1.0f, 1.0f, 0.0f,		box_s, box_t,	0.0f, -1.0f, 0.0f,
			// 윗면
			-0.25f, 0.5f, -0.25f, 0.0f, 1.0f, 1.0f,		0.0f, box_t,	0.0f, 1.0f, 0.0f,
			0.25f, 0.5f, 0.25f, 0.0f, 1.0f, 1.0f,		box_s, 0.0f,	0.0f, 1.0f, 0.0f,
			0.25f, 0.5f, -0.25f, 0.0f, 1.0f, 1.0f,		box_s, box_t,	0.0f, 1.0f, 0.0f,

			0.25f, 0.5f, 0.25f, 0.0f, 1.0f, 1.0f,		box_s, 0.0f,	0.0f, 1.0f, 0.0f,
			-0.25f, 0.5f, -0.25f, 0.0f, 1.0f, 1.0f,		0.0f, box_t,	0.0f, 1.0f, 0.0f,
			-0.25f, 0.5f, 0.25f, 0.0f, 1.0f, 1.0f,		0.0f, 0.0f,		0.0f, 1.0f, 0.0f
		};

		// 박스 10개 포지션 설정
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, -6.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, -9.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, -12.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, 6.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, -3.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, 3.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, 0.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, 9.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, 12.0f));
		boxPositions.push_back(vmath::vec3(10.0f, 0.0f, 15.0f));
		boxPositions_B = vmath::vec3(-30.0f, 0.0f, 30.0f);
		// VBO를 생성하여 vertices 값들을 복사
		glBindBuffer(GL_ARRAY_BUFFER, VBOs[1]);
		glBufferData(GL_ARRAY_BUFFER, sizeof(box_vertices), box_vertices, GL_STATIC_DRAW);

		// VBO를 나누어서 각 버텍스 속성으로 연결
		// 위치 속성 (location = 0)
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		// 컬러 속성 (location = 1)
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(3 * sizeof(float)));
		glEnableVertexAttribArray(1);
		// 텍스처 좌표 속성 (location = 2)
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(6 * sizeof(float)));
		glEnableVertexAttribArray(2);
		// 노멀 속성 (location = 3)
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(8 * sizeof(float)));
		glEnableVertexAttribArray(3);

		// VBO 및 버텍스 속성을 다 했으니 VBO와 VAO를 unbind한다.
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);

		// Diffuse Map 이미지 로드 및 설정
		load_texture(textures[1], "container2.png", GL_RGB, GL_RGBA);

		// Specular Map 이미지 로드 및 설정
		load_texture(textures[2], "container2_specular.png", GL_RGB, GL_RGBA);

		load_texture(textures[3], "building.jpg", GL_RGB, GL_RGB);
		// framebuffer 설정 --------------------------------------------------
		glGenFramebuffers(1, &FBO);
		glBindFramebuffer(GL_FRAMEBUFFER, FBO);
		// color buffer 텍스처 생성 및 연결
		glGenTextures(1, &FBO_texture);
		glBindTexture(GL_TEXTURE_2D, FBO_texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, info.windowWidth, info.windowHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, FBO_texture, 0);
		// depth&stencil buffer를 위한 Render Buffer Object 생성 및 연결
		GLuint RBO;
		glGenRenderbuffers(1, &RBO);
		glBindRenderbuffer(GL_RENDERBUFFER, RBO);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, info.windowWidth, info.windowHeight);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);
		// Framebuffer가 정상적으로 만들어 졌는지 확인
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
			glfwTerminate();
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		// Camera setup ------------------------------------
		camera.eye = vmath::vec3(-0.5f, 2.5f, -1.2f);
		camera.center = vmath::vec3(0.5f, 2.5f, -1.2f);
		camera.up = vmath::vec3(0.0, 1.0, 0.0);
		camera.fov = 50.f;


	}

	// 애플리케이션 끝날 때 호출된다.
	virtual void shutdown()
	{
		glDeleteProgram(shader_program);
		glDeleteProgram(shader_program_screen);
		glDeleteTextures(4, textures);
		glDeleteBuffers(2, EBOs);
		glDeleteBuffers(3, VBOs);
		glDeleteVertexArrays(3, VAOs);
		glDeleteProgram(shader_programs[1]);
	}

	// 렌더링 virtual 함수를 작성해서 오버라이딩한다.
	virtual void render(double currentTime)
	{

		if (objposition[0] >= 32 && objposition[0] <= 36 && objposition[2] >= 28 && objposition[2] <= 32 &&  rotate.frontVector[2] >= 0.98) {

			pause = true;
		}
		lightposition= objposition+rightVector*2+rotate.frontVector*7;
		if (lightposition[0] >= 9.5 && lightposition[0] <= 11.5 && lightposition[2] >= -13.5 && lightposition[2] <= 16.5) {
			initValues();
		}
		if (lightposition[0] >= -45 && lightposition[0] <= -15 && lightposition[2] >= 15 && lightposition[2] <= 45) {
			initValues();
		}
		lightposition = (objposition - rightVector * 2 + rotate.frontVector * 7);
		if (lightposition[0] >= 9.5 && lightposition[0] <= 11.5 && lightposition[2] >= -13.5 && lightposition[2] <= 16.5) {
			initValues();
		}
		if (lightposition[0] >= -45 && lightposition[0] <= -15 && lightposition[2] >= 15 && lightposition[2] <= 45) {
			initValues();
		}
		lightposition = objposition + rightVector * 2 - rotate.frontVector * 7;
		if (lightposition[0] >= 9.5 && lightposition[0] <= 11.5 && lightposition[2] >= -13.5 && lightposition[2] <= 16.5) {
			initValues();
		}
		if (lightposition[0] >= -45 && lightposition[0] <= -15 && lightposition[2] >= 15 && lightposition[2] <= 45) {
			initValues();
		}
		lightposition = objposition - rightVector * 2 - rotate.frontVector * 7;
		if (lightposition[0] >= 9.5 && lightposition[0] <= 11.5 && lightposition[2] >= -13.5 && lightposition[2] <= 16.5) {
			initValues();
		}
		if (lightposition[0] >= -45 && lightposition[0] <= -15 && lightposition[2] >= 15 && lightposition[2] <= 45) {
			initValues();
		}
		if (pause) {
			previousTime = currentTime;
			return;
		}

		animationTime += currentTime - previousTime;
		previousTime = currentTime;

		// Render-To-Texture Framebuffer 바인딩 ----------------------------------------
		// FBO 바인딩
		glBindFramebuffer(GL_FRAMEBUFFER, FBO);
		glEnable(GL_DEPTH_TEST);
		// FBO에 연결된 버퍼들의 값을 지우고, 뎁스 테스팅 활성화
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		//const GLfloat color[] = { (float)sin(currentTime) * 0.5f + 0.5f, (float)cos(currentTime) * 0.5f + 0.5f, 0.0f, 1.0f };
		const GLfloat black[] = { 0.0f, 0.0f, 0.0f, 1.0f };
		glClearBufferfv(GL_COLOR, 0, black);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);

		camera3.eye = objposition +rightVector*3;
		camera3.eye = camera3.eye + rotate.frontVector * 2;
		camera3.center = camera3.eye - rotate.frontVector;
		camera4.eye = objposition - rightVector * 3;
		camera4.eye = camera4.eye + rotate.frontVector * 2;
		camera4.center = camera4.eye - rotate.frontVector;
		vmath::mat4 lookAt_S = vmath::lookat(camera3.eye, camera3.center, camera3.up);
		vmath::mat4 projM_S = vmath::perspective(camera3.fov, (float)info.windowWidth / info.windowHeight, 0.1f, 1000.0f);
		vmath::vec3 viewPos = camera3.eye;

		if (!screenright) {

			lookAt_S = camera4.lookat();
			projM_S = camera4.perspective(info.windowWidth, info.windowHeight, 0.1f, 1000.0f);
			viewPos = camera4.eye;
		}
		// 라이팅 설정 ---------------------------------------
		float r = 2.f;
		vmath::vec3 pointLightPos[] = { objposition + rotate.frontVector *7 + rightVector * 1.5 +vmath::vec3(0.0f, -1.7f, 0.0f),
			objposition + rotate.frontVector * 7 - rightVector * 1.5 + vmath::vec3(0.0f, -1.7f, 0.0f) };
		vmath::vec3 lightColor(1.0f, 1.0f, 1.0f);

		// 모델 그리기 ---------------------------------------
		glUseProgram(shader_program);

		glUniformMatrix4fv(glGetUniformLocation(shader_program, "projection"), 1, GL_FALSE, projM_S);
		glUniformMatrix4fv(glGetUniformLocation(shader_program, "view"), 1, GL_FALSE, lookAt_S);
		glUniform3fv(glGetUniformLocation(shader_program, "viewPos"), 1, viewPos);

		glUniform3f(glGetUniformLocation(shader_program, "dirLight.direction"), rotate.frontVector[0], rotate.frontVector[1], rotate.frontVector[2]);

		glUniform3f(glGetUniformLocation(shader_program, "dirLight.ambient"), 0.05f, 0.05f, 0.05f);
		glUniform3f(glGetUniformLocation(shader_program, "dirLight.diffuse"), 0.4f, 0.4f, 0.4f);
		glUniform3f(glGetUniformLocation(shader_program, "dirLight.specular"), 0.5f, 0.5f, 0.5f);

		glUniform3fv(glGetUniformLocation(shader_program, "pointLights[0].position"), 1, pointLightPos[0]);

		if (drawLight) {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].ambient"), 0.05f, 0.05f, 0.05f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].diffuse"), 0.8f, 0.8f, 0.8f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].specular"), 1.0f, 1.0f, 1.0f);

		}
		else {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].ambient"), 0.f, 0.0f, 0.0f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].diffuse"), 0.f, 0.f, 0.f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].specular"), 0.f, 0.f, 0.f);

		}
		glUniform1f(glGetUniformLocation(shader_program, "pointLights[0].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_program, "pointLights[0].c2"), 0.032f);
		glUniform3fv(glGetUniformLocation(shader_program, "pointLights[1].position"), 1, pointLightPos[1]);

		if (drawLight) {
		glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].ambient"), 0.05f, 0.05f, 0.05f);
		glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].diffuse"), 0.8f, 0.8f, 0.8f);
		glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].specular"), 1.0f, 1.0f, 1.0f);

		}
		else {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].ambient"), 0.f, 0.0f, 0.0f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].diffuse"), 0.f, 0.f, 0.f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].specular"), 0.f, 0.f, 0.f);

		}
		glUniform1f(glGetUniformLocation(shader_program, "pointLights[1].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_program, "pointLights[1].c2"), 0.032f);
		/*
		glUniform3fv(glGetUniformLocation(shader_program, "spotLight.position"), 1, camera.eye);
		glUniform3fv(glGetUniformLocation(shader_program, "spotLight.direction"), 1, camera.center - camera.eye);
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.cutOff"), (float)cos(vmath::radians(12.5)));
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.outerCutOff"), (float)cos(vmath::radians(15.5)));
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.c2"), 0.032f);
		glUniform3f(glGetUniformLocation(shader_program, "spotLight.ambient"), 0.0f, 0.0f, 0.0f);
		glUniform3f(glGetUniformLocation(shader_program, "spotLight.diffuse"), 1.0f, 1.0f, 1.0f);
		glUniform3f(glGetUniformLocation(shader_program, "spotLight.specular"), 1.0f, 1.0f, 1.0f);*/
		if (lineMode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

		vmath::mat4 model = vmath::translate(objModel.position) *
			vmath::rotate(rotate.rotateangle, rotate.rotate) *
			vmath::scale(0.001f);
		glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE, model);
		objModel.draw(shader_program);

		GLint uniform_transform2 = glGetUniformLocation(shader_programs[1], "transform");
		vmath::vec3 boxColor(1.0f, 0.5f, 0.31f);


		// 박스 그리기 ---------------------------------------
		vmath::mat4 transM = vmath::translate(vmath::vec3((float)sin(currentTime * 0.5f), 0.0f, (float)cos(currentTime * 0.5f) * 0.7f));
		float angle = currentTime * 100;
		vmath::mat4 rotateM = vmath::rotate(0.f, 0.0f, 1.0f, 0.0f);

		glUseProgram(shader_programs[1]);

		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "projection"), 1, GL_FALSE, projM_S);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "view"), 1, GL_FALSE, lookAt_S);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, rotateM);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "viewPos"), 1, viewPos);
		float shininess = 32.f;
		glUniform1f(glGetUniformLocation(shader_programs[1], "material.shininess"), shininess);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.diffuse"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textures[1]);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.specular"), 1);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textures[2]);
		vmath::vec3 lightAmbient(0.2f, 0.2f, 0.2f);
		vmath::vec3 lightDiffuse(0.5f, 0.5f, 0.5f);
		vmath::vec3 lightSpecular(1.0f, 1.0f, 1.0f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "light.specular"), 1, lightSpecular);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.direction"), rotate.frontVector[0], rotate.frontVector[1], rotate.frontVector[2]);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.ambient"), 0.5f, 0.5f, 0.5f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.diffuse"), 0.4f, 0.4f, 0.4f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.specular"), 0.5f, 0.5f, 0.5f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "pointLights[0].position"), 1, pointLightPos[0]);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].ambient"), 0.5f, 0.5f, 0.5f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].diffuse"), 0.8f, 0.8f, 0.8f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].specular"), 1.0f, 1.0f, 1.0f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[0].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[0].c2"), 0.032f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "pointLights[1].position"), 1, pointLightPos[1]);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].ambient"), 0.5f, 0.5f, 0.5f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].diffuse"), 0.8f, 0.8f, 0.8f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].specular"), 1.0f, 1.0f, 1.0f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[1].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[1].c2"), 0.032f);/*
		glUniform3fv(glGetUniformLocation(shader_programs[1], "pointLights[2].position"), 1, pointLightPos[2]);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[2].ambient"), 0.0f, 0.0f, 0.05f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[2].diffuse"), 0.0f, 0.0f, 0.8f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[2].specular"), 0.0f, 0.0f, 1.0f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[2].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[2].c2"), 0.032f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "spotLight.position"), 1, eye);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "spotLight.direction"), 1, center - eye);
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.cutOff"), (float)cos(vmath::radians(12.5)));
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.outerCutOff"), (float)cos(vmath::radians(15.5)));
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.c2"), 0.032f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "spotLight.ambient"), 0.0f, 0.0f, 0.0f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "spotLight.diffuse"), 1.0f, 1.0f, 1.0f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "spotLight.specular"), 1.0f, 1.0f, 1.0f);*/

		glBindVertexArray(VAOs[1]);
		for (int i = 0; i < boxPositions.size(); i++)
		{
			float angle = 20.f * i;
			vmath::mat4 model = vmath::translate(boxPositions[i]) *
				vmath::rotate(0.f, 1.0f, 1.0f, 1.f) *
				vmath::scale(5.0f);
			glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, model);
			glDrawArrays(GL_TRIANGLES, 0, 36);
		}
		vmath::mat4 model_B = vmath::translate(boxPositions_B) *
			vmath::rotate(0.f, 1.0f, 1.0f, 1.f) *
			vmath::scale(50.0f);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.diffuse"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textures[3]);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.specular"), 1);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textures[3]);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, model_B);
		glDrawArrays(GL_TRIANGLES, 0, 36);

		vmath::mat4 model_floor = 
			vmath::rotate(0.f, 1.0f, 1.0f, 1.f) *
			vmath::scale(50.f);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, model_floor);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.diffuse"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textures[0]);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.specular"), 1);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textures[0]);
		glBindVertexArray(VAOs[0]);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		// 윈도우 Framebuffer 바인딩 ----------------------------------------
		// 기본 Framebuffer로 되돌리기
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		// 버퍼들의 값 지우기
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		// 모델 그리기 ---------------------------------------
		glUseProgram(shader_program);

		// 카메라 매트릭스 계산
		vmath::mat4 lookAt = camera.lookat();
		vmath::mat4 projM = camera.perspective(info.windowWidth, info.windowHeight, 0.1f, 1000.0f);
		vmath::vec3 viewPos_M = camera.eye;
		if (cameraturn) {

			lookAt = camera2.lookat();
			projM = camera2.perspective(info.windowWidth, info.windowHeight, 0.1f, 1000.0f);
			viewPos_M = camera2.eye;
		}

		glUniformMatrix4fv(glGetUniformLocation(shader_program, "projection"), 1, GL_FALSE, projM);
		glUniformMatrix4fv(glGetUniformLocation(shader_program, "view"), 1, GL_FALSE, lookAt);

		glUniform3fv(glGetUniformLocation(shader_program, "viewPos"), 1, viewPos_M);

		glUniform3f(glGetUniformLocation(shader_program, "dirLight.direction"), rotate.frontVector[0], rotate.frontVector[1], rotate.frontVector[2]);
		glUniform3f(glGetUniformLocation(shader_program, "dirLight.ambient"), 0.05f, 0.05f, 0.05f);
		glUniform3f(glGetUniformLocation(shader_program, "dirLight.diffuse"), 0.4f, 0.4f, 0.4f);
		glUniform3f(glGetUniformLocation(shader_program, "dirLight.specular"), 0.5f, 0.5f, 0.5f);

		glUniform3fv(glGetUniformLocation(shader_program, "pointLights[0].position"), 1, pointLightPos[0]);
		if (drawLight) {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].ambient"), 0.05f, 0.05f, 0.05f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].diffuse"), 0.8f, 0.8f, 0.8f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].specular"), 1.0f, 1.0f, 1.0f);

		}
		else {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].ambient"), 0.f, 0.0f, 0.0f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].diffuse"), 0.f, 0.f, 0.f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[0].specular"), 0.f, 0.f, 0.f);

		}
		glUniform1f(glGetUniformLocation(shader_program, "pointLights[0].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_program, "pointLights[0].c2"), 0.032f);
		glUniform3fv(glGetUniformLocation(shader_program, "pointLights[1].position"), 1, pointLightPos[1]);

		if (drawLight) {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].ambient"), 0.05f, 0.05f, 0.05f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].diffuse"), 0.8f, 0.8f, 0.8f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].specular"), 1.0f, 1.0f, 1.0f);

		}
		else {
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].ambient"), 0.f, 0.0f, 0.0f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].diffuse"), 0.f, 0.f, 0.f);
			glUniform3f(glGetUniformLocation(shader_program, "pointLights[1].specular"), 0.f, 0.f, 0.f);

		}
		/*
		glUniform3fv(glGetUniformLocation(shader_program, "spotLight.position"), 1, camera.eye);
		glUniform3fv(glGetUniformLocation(shader_program, "spotLight.direction"), 1, camera.center - camera.eye);
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.cutOff"), (float)cos(vmath::radians(12.5)));
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.outerCutOff"), (float)cos(vmath::radians(15.5)));
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_program, "spotLight.c2"), 0.032f);
		glUniform3f(glGetUniformLocation(shader_program, "spotLight.ambient"), 0.0f, 0.0f, 0.0f);
		glUniform3f(glGetUniformLocation(shader_program, "spotLight.diffuse"), 1.0f, 1.0f, 1.0f);
		glUniform3f(glGetUniformLocation(shader_program, "spotLight.specular"), 1.0f, 1.0f, 1.0f);*/

		if (lineMode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		vmath::mat4 model1 = vmath::translate(objModel.position) * 
				vmath::rotate(rotate.rotateangle, rotate.rotate) *
				vmath::scale(0.001f);
		glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE, model1);
		objModel.draw(shader_program);

		vmath::mat4 model2_h = vmath::translate(objposition + rotate.frontVector * 2 + vmath::vec3(0.0f, -1.0f, 0.0f)) *
			vmath::rotate(rotate.right, 1.f, 0.f, 0.f) *
			vmath::scale(0.1f);
		glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE, model2_h); 
		pyramidModel.draw(shader_program);
		vmath::mat4 model2_g = vmath::translate(34.f,5.f,30.f) *
			vmath::rotate(0.f, 1.f, 0.f, 0.f) *
			vmath::scale(1.f);
		glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE, model2_g);
		pyramidModel.draw(shader_program);

		glUseProgram(shader_programs[1]);

		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "projection"), 1, GL_FALSE, projM);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "view"), 1, GL_FALSE, lookAt);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, rotateM);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "viewPos"), 1, viewPos);
		glUniform1f(glGetUniformLocation(shader_programs[1], "material.shininess"), shininess);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.diffuse"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textures[1]);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.specular"), 1);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textures[2]);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "light.specular"), 1, lightSpecular);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.direction"), rotate.frontVector[0], rotate.frontVector[1], rotate.frontVector[2]);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.ambient"), 0.5f, 0.5f, 0.5f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.diffuse"), 0.4f, 0.4f, 0.4f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "dirLight.specular"), 0.5f, 0.5f, 0.5f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "pointLights[0].position"), 1, pointLightPos[0]);
		if (drawLight) {
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].ambient"), 0.5f, 0.5f, 0.5f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].diffuse"), 0.8f, 0.8f, 0.8f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].specular"), 1.0f, 1.0f, 1.0f);

		}
		else {
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].ambient"), 0.f, 0.0f, 0.0f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].diffuse"), 0.f, 0.f, 0.f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[0].specular"), 0.f, 0.f, 0.f);

		}
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[0].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[0].c2"), 0.032f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "pointLights[1].position"), 1, pointLightPos[1]);
		if (drawLight) {
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].ambient"), 0.5f, 0.5f, 0.5f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].diffuse"), 0.8f, 0.8f, 0.8f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].specular"), 1.0f, 1.0f, 1.0f);

		}
		else {
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].ambient"), 0.f, 0.0f, 0.0f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].diffuse"), 0.f, 0.f, 0.f);
			glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[1].specular"), 0.f, 0.f, 0.f);

		}
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[1].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[1].c2"), 0.032f);/*
		glUniform3fv(glGetUniformLocation(shader_programs[1], "pointLights[2].position"), 1, lightPos[2]);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[2].ambient"), 0.0f, 0.0f, 0.05f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[2].diffuse"), 0.0f, 0.0f, 0.8f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "pointLights[2].specular"), 0.0f, 0.0f, 1.0f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[2].c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "pointLights[2].c2"), 0.032f);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "spotLight.position"), 1, eye);
		glUniform3fv(glGetUniformLocation(shader_programs[1], "spotLight.direction"), 1, center - eye);
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.cutOff"), (float)cos(vmath::radians(12.5)));
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.outerCutOff"), (float)cos(vmath::radians(15.5)));
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.c1"), 0.09f);
		glUniform1f(glGetUniformLocation(shader_programs[1], "spotLight.c2"), 0.032f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "spotLight.ambient"), 0.0f, 0.0f, 0.0f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "spotLight.diffuse"), 1.0f, 1.0f, 1.0f);
		glUniform3f(glGetUniformLocation(shader_programs[1], "spotLight.specular"), 1.0f, 1.0f, 1.0f);*/
		glBindVertexArray(VAOs[1]);

		for (int i = 0; i < boxPositions.size(); i++)
		{
			float angle = 20.f * i;
			vmath::mat4 model = vmath::translate(boxPositions[i]) *
				vmath::rotate(0.f, 1.0f, 1.0f, 1.f) *
				vmath::scale(5.0f);
			glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, model);
			glDrawArrays(GL_TRIANGLES, 0, 36);
		}
		vmath::mat4 model2_B = vmath::translate(boxPositions_B) *
			vmath::rotate(0.f, 1.0f, 1.0f, 1.f) *
			vmath::scale(50.0f);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.diffuse"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textures[3]);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.specular"), 1);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textures[3]);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, model2_B);
		glDrawArrays(GL_TRIANGLES, 0, 36);

		vmath::mat4 model2_floor =
			vmath::rotate(0.f, 1.0f, 1.0f, 1.f) *
			vmath::scale(50.f);
		glUniformMatrix4fv(glGetUniformLocation(shader_programs[1], "model"), 1, GL_FALSE, model2_floor);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.diffuse"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textures[0]);
		glUniform1i(glGetUniformLocation(shader_programs[1], "material.specular"), 1);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textures[0]);
		glBindVertexArray(VAOs[0]);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		// FBO Texture를 쉐이더 프로그램에 연결
		glUseProgram(shader_program_screen);
		glDisable(GL_DEPTH_TEST);

		float normalKernel[] = {
			0.f, 0.f,0.f,
			0.f, 1.f, 0.f,
			0.f, 0.f, 0.f
		};
		float blurKernel[] = {
			0.1f, 0.2f,0.1f,
			0.2f, 0.4f, 0.2f,
			0.1f, 0.2f, 0.1f
		};
		float sharpenKernel[] = {
			-1.f, -1.f, -1.f,
			-1.f, 9.f, -1.f,
			-1.f, -1.f, -1.f
		};
		float edgeKernel[] = {
			1.f, 1.f, 1.f,
			1.f, -8.f, 1.f,
			1.f, 1.f, 1.f
		};
		glUniform1i(glGetUniformLocation(shader_program_screen, "screenTexture"), 0);
		if (edgeKernelMode) {
			glUniform1fv(glGetUniformLocation(shader_program_screen, "kernel"), 9, edgeKernel);
		}
		else if (sharpenKernelMode) {
			glUniform1fv(glGetUniformLocation(shader_program_screen, "kernel"), 9, sharpenKernel);
		}
		else if (blurKernelMode) {
			glUniform1fv(glGetUniformLocation(shader_program_screen, "kernel"), 9, blurKernel);
		}
		else  {
			glUniform1fv(glGetUniformLocation(shader_program_screen, "kernel"), 9, normalKernel);
		}
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, FBO_texture);
		glBindVertexArray(VAO_screen);
		if (screenright) {
			if (drawScreen) {

				glDrawArrays(GL_TRIANGLES, 0, 6);
			}

		}
		glUseProgram(shader_program_screen);
		glBindVertexArray(VAO_screen2);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, FBO_texture);
		if (!screenright) {
			if (drawScreen) {

				glDrawArrays(GL_TRIANGLES, 0, 6);
			}

		}

	}

	virtual void onResize(int w, int h)
	{
		sb7::application::onResize(w, h);

		if (glViewport != NULL)
			glViewport(0, 0, info.windowWidth, info.windowHeight);
	}

	virtual void init()
	{
		sb7::application::init();

		info.samples = 8;
		info.flags.debug = 1;
	}

	virtual void onKey(int key, int action)
	{
		if (action == GLFW_PRESS || action == GLFW_REPEAT) {
			switch (key) {
			case ' ': // 스페이스바
				pause = !pause;
				break;
			case '1':
				screenright = !screenright;
				break;
			case '2':
				drawLight = !drawLight;
				break;
			case '3':
				if (i == 0) {

					edgeKernelMode = true;
					sharpenKernelMode = false;
					blurKernelMode = false;
					normalKernelMode = false;
				}
				else if (i == 1) {

					edgeKernelMode = false;
					sharpenKernelMode = true;
					blurKernelMode = false;
					normalKernelMode = false;
				}
				else if (i == 2) {

					edgeKernelMode = false;
					sharpenKernelMode = false;
					blurKernelMode = true;
					normalKernelMode = false;
				}
				else{

					edgeKernelMode = false;
					sharpenKernelMode = false;
					blurKernelMode = false;
					normalKernelMode = true;
					i = -1;
				}
				i += 1;
				break;
			case '4':
				drawScreen = !drawScreen;
				break;
			case '5':
				cameraturn = !cameraturn;
				break;
			case 'M':
				lineMode = !lineMode;
				break;
			case 'R':
				initValues();
				break;
			case 'W':
				rotate.moveAlongDirection(FORWARD);
				objModel.position += rotate.translate;
				objposition += rotate.translate;
				rightVector = vmath::normalize(vmath::cross(rotate.frontVector, camera.up));
				camera.eye = objposition - rightVector;
				camera.eye = camera.eye - rotate.frontVector/3;
				camera.center = camera.eye + rotate.frontVector;
				camera2.eye = objposition + vmath::vec3(0.0, 3.0, 0.0);
				//camera2.eye = camera2.eye - rotate.frontVector / 3;
				camera2.center = camera.center + rightVector;
				//objModel.moveAlongDirection(FORWARDO);
				break;
			case 'S':
				rotate.moveAlongDirection(BACKWARD);
				objModel.position += rotate.translate;
				objposition += rotate.translate;
				rightVector = vmath::normalize(vmath::cross(rotate.frontVector, camera.up));
				camera.eye = objposition - rightVector;
				camera.eye = camera.eye - rotate.frontVector / 3;
				camera.center = camera.eye + rotate.frontVector;
				camera2.eye = objposition + vmath::vec3(0.0, 3.0, 0.0);
				//camera2.eye = camera2.eye - rotate.frontVector / 3;
				camera2.center = camera.center + rightVector;
				//objModel.moveAlongDirection(BACKWARDO);
				break;
			case 'D':
				rotate.moveAlongDirection(RIGHT);
				//objModel.moveAlongDirection(RIGHTO);
				break;
			case 'A':
				rotate.moveAlongDirection(LEFT);
				//objModel.moveAlongDirection(LEFTO);
				break;
			default:
				break;
			};
		}
	}

	virtual void onMouseButton(int button, int action)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		{
			mouseDown = true;

			int x, y;
			getMousePosition(x, y);
			last_mouse_x = x;
			last_mouse_y = y;
		}
		else
		{
			mouseDown = false;
		}
	}

	virtual void onMouseMove(int x, int y)
	{
		if (mouseDown)
		{
			//objYangle += float(x - mousePostion[0]) / 2.f;
			//mousePostion = vmath::vec2(float(x), float(y));
			last_mouse_x = x;
			last_mouse_y = y;
		}
	}

	virtual void onMouseWheel(int pos)
	{
		//camera.onMouseWheel(pos);
	}

	void initValues()
	{
		screenright = true;
		drawLight = true;
		drawScreen = true;
		objposition = vmath::vec3(0.f, 2.5f, 0.f);
		lightposition = vmath::vec3(0.f, 0.8f, 0.f);
		cameraturn = false;
		pause = false;
		animationTime = 0;
		previousTime = 0;
		lineMode = false;
		edgeKernelMode = false;
		sharpenKernelMode = false;
		blurKernelMode = false;
		normalKernelMode = true;
		i = 0;
		objModel.setinit();
		mouseDown = false;
		camera.eye = vmath::vec3(-0.5f, 3.5f, -1.2f);
		camera.center = vmath::vec3(0.5f, 2.5f, -1.2f);
		camera.up = vmath::vec3(0.0, 1.0, 0.0);
		camera.fov = 50.f;
		camera3.eye = vmath::vec3(-0.5f, 3.5f, -1.2f);
		camera3.center = vmath::vec3(0.5f, 2.5f, -1.2f);
		camera3.up = vmath::vec3(0.0, 1.0, 0.0);
		camera3.fov = 50.f;
		rotate.setinit();
		rightVector = vmath::normalize(vmath::cross(rotate.frontVector, camera.up));
	}


private:
	int i;
	vmath::vec3 rightVector;
	GLuint shader_program;
	vmath::vec3 objposition;
	vmath::vec3 lightposition;
	vmath::vec3 boxPositions_B;
	GLuint shader_programs[3];
	Model objModel, pyramidModel, h_Model;
	Rotate rotate;
	bool screenright, drawLight, drawScreen, cameraturn;
	bool lineMode;
	bool edgeKernelMode, sharpenKernelMode, blurKernelMode, normalKernelMode;
	bool pause;
	double previousTime;
	double animationTime;

	GLuint VAOs[3], VBOs[3], EBOs[2];
	GLuint textures[4];

	std::vector<vmath::vec3> boxPositions;
	int last_mouse_x, last_mouse_y;
	bool mouseDown;
	GLuint VAO_screen2, VBO_screen2;
	GLuint FBO, FBO_texture;
	GLuint VAO_screen, VBO_screen;
	GLuint shader_program_screen;

	Camera camera, camera2, camera3,camera4;
};

// DECLARE_MAIN의 하나뿐인 인스턴스
DECLARE_MAIN(my_application)