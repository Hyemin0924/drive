#pragma once

#include <vmath.h>

#define MAX_FOV 120.f
#define MIN_FOV 10.f


enum MoveDirection {
	FORWARD,
	BACKWARD,
	LEFT,
	RIGHT
};
class Rotate {
public:
	void setinit() {
		rotateangle = 0.0f;
		rotate = vmath::vec3(0.0f, -1.f, 0.0f);
		translate = vmath::vec3(0.0f, 0.0f, 0.0f);
		right = 0.0f;
		rightA = 0.0f;
		frontVector = vmath::normalize(vmath::vec3(1.f, 0.f, 0.f)); 
		backVector = vmath::normalize(vmath::vec3(-1.f, 0.f, 0.f));
	}
	float rotateangle;
	vmath::vec3 rotate;
	vmath::vec3 translate;
	float right;
	float rightA;
	vmath::vec3 frontVector = vmath::normalize(vmath::vec3(1.f, 0.f, 0.f));
	vmath::vec3 backVector = vmath::normalize(vmath::vec3(-1.f, 0.f, 0.f));
	Rotate(vmath::vec3 _rotate = vmath::vec3(0.0f,-1.f,0.0f),
		vmath::vec3 _translate = vmath::vec3(0.0f, 0.0f, 0.0f),float _right=0.0f,  float _rightA = 0.0f, float _rotateangle = 0.0f){
		rotate = _rotate;
		translate = _translate;
		right = _right;
		rightA = _rightA;
		rotateangle = _rotateangle;
	}
	void setvector(MoveDirection dir) {
		float movingStep = 0.05f;
		if (dir == FORWARD) {
			/*
			vmath::mat4 rotationMatrix = vmath::rotate(right, vmath::vec3(0.0f, 1.0f, 0.0f));
			vmath::mat4 rotatedFront = rotationMatrix * vmath::vec4(frontVector, 0.0f);
			vmath::vec3 rotatedFrontVector = vmath::vec3(rotatedFront[0][0], rotatedFront[0][1], rotatedFront[0][2]);

			frontVector = vmath::normalize(rotatedFrontVector);
			*/
			vmath::mat4 rotationBMatrix = vmath::rotate(-1*right, vmath::vec3(0.0f, 1.0f, 0.0f));
			vmath::mat4 rotatedBack = rotationBMatrix * vmath::vec4(backVector, 0.0f);
			vmath::vec3 rotatedbackVector = vmath::vec3(rotatedBack[0][0], rotatedBack[0][1], rotatedBack[0][2]);
			backVector = vmath::normalize(rotatedbackVector);
			frontVector = -backVector;
			translate = frontVector * movingStep;
		}

		if (dir == BACKWARD) {
			/*
			vmath::mat4 rotationMatrix = vmath::rotate(-1*right, vmath::vec3(0.0f, 1.0f, 0.0f));
			vmath::mat4 rotatedFront = rotationMatrix * vmath::vec4(frontVector, 0.0f);
			vmath::vec3 rotatedFrontVector = vmath::vec3(rotatedFront[0][0], rotatedFront[0][1], rotatedFront[0][2]);

			frontVector = rotatedFrontVector;*/

			vmath::mat4 rotationBMatrix = vmath::rotate(right, vmath::vec3(0.0f, 1.0f, 0.0f));
			vmath::mat4 rotatedBack = rotationBMatrix * vmath::vec4(backVector, 0.0f);
			vmath::vec3 rotatedbackVector = vmath::vec3(rotatedBack[0][0], rotatedBack[0][1], rotatedBack[0][2]);
			backVector = vmath::normalize(rotatedbackVector);
			frontVector = -backVector;
			translate = backVector * movingStep;
		}

	}

	void moveAlongDirection(MoveDirection direction)
	{

		if (direction == FORWARD) {
			setvector(FORWARD);
			rotateangle += right;

			if (right > 0) {
				right -= 1.f;
			}
			else if (right < 0) {
				right += 1.f;
			}
		}
		if (direction == BACKWARD) {
			rotateangle -= 1 * right;
			setvector(BACKWARD);
			if (right > 0) {
				right -= 1.f;
			}
			else if (right < 0) {
				right += 1.f;
			}
		}
		if (direction == RIGHT) {
			if(right<10.f)
			right +=1.f;

		}
		if (direction == LEFT) {
			if (right >- 10.f)
				right -= 1.f;
		}

	}

};
