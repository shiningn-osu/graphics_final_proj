///\file main.cpp
///minimalistic implementation of the color2gray algorithms.

//in an attempt to make this code as widely useable as possible, while minimizing
//dependencies, i'm using ppm images.

//Copyright 2005 sven olsen and amy gooch

#define _USE_MATH_DEFINES

#include <math.h>
#include <stdio.h>
#include <iostream>
#include <time.h>

#include "amy_colors.h"
#include "images.h"

#include "cstring"
#include <string>

#include "amy_colors.h"
#include "images.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Defaults (one place only; previously set in three different spots).
float alpha = 10;					// max contrast chroma can add, in L* units
float theta = 45.0f * M_PI / 180;	// chroma axis, radians
float cos_theta, sin_theta;			// filled in from theta before solving
int r = 0;							// mu: neighborhood radius, 0 = compare every pixel

//variables controlling the quantization based acceleration.
bool quantize=false;
int q_colors=512;	// 8 bins per RGB channel; nearly identical to the next solve

const float d2r = M_PI / 180.0;
const float r2d = 180.0 / M_PI;

float * ColorImage::calc_d() {
	float * d = new float [N];
	int i,j;
	for( i=0; i<N;i++) d[i] = 0;
	

	if(quantize) {
		int p;
		for( i=0; i<N;i++) for(p=0;p<(int)qdata.size();p++)
				d[i]+=calc_qdelta(i,p);
		
	}
	else {

		//more obvious but slower code for the unquantized full solve.
		/*for( i=0; i<N;i++) for(j=0;j<N;j++) {
			float delta = calc_delta(i,j);
			d[i]+=delta;
		}*/

		for( i=0; i<N;i++) for(j=i+1;j<N;j++) {

			
			float delta = calc_delta(i,j);
			d[i]+=delta;
			d[j]-=delta;
		}
		
	}
	return d;
}

float * ColorImage::r_calc_d(int r) {
	float * d = new float [N];
	int i;
	for( i=0; i<N;i++) d[i] = 0;

	// d[i] = sum of delta(i,j) over neighbors j of i.
	// The old code also did d[j] -= delta here; since every neighbor j later
	// visits i as well, that counted each pair twice and, once the solver
	// converged, doubled all of the contrast.
	int x, y;
	for(x=0;x<w;x++) for(y=0;y<h;y++) {
		int xx,yy;

		i=x+y*w;

		for(xx=x-r;xx<=x+r;xx++) {
			if(xx<0 || xx>=w) continue;
			for(yy=y-r;yy<=y+r;yy++) 		{
				if (yy>=h || yy<0) continue;	
				int j=xx+yy*w;
				d[i]+=calc_delta(i,j);
			}
		}
	}
	return d;
}

void GrayImage::r_solve(const float *d, int r) {

	// Gauss-Seidel relaxation. Runs until no pixel changes by more than
	// 'tolerance' (L* units, range 0-100) instead of a fixed 30 sweeps,
	// which stopped long before convergence on larger neighborhoods.
	const int max_iters = 2000;
	const float tolerance = 1e-3f;
	int k, x, y;

	for(k=0;k<max_iters;k++) {
		float max_change = 0;

		for(x=0;x<w;x++) for(y=0;y<h;y++) {
			float sum=0;
			int count=0;
			int xx,yy;

			for(xx=x-r;xx<=x+r;xx++) {
				if(xx<0 || xx>=w) continue;
				for(yy=y-r;yy<=y+r;yy++) 		{
					if (yy>=h || yy<0) continue;
					if (xx>==x && yy==y) continue;	// neighbors only
					sum+=data[xx+yy*w];
					count++;
				}
			}

			float next = (d[x+w*y] + sum) / (float)count;
			max_change = fmaxf(max_change, fabsf(next - data[x+w*y]));
			data[x+y*w]=next;
		}

		if(k % 25 == 0) printf("iter %d, largest change %.5f\n", k, max_change);
		if(max_change < tolerance) {
			printf("converged after %d iterations.\n", k+1);
			return;
		}
	}
	printf("stopped after %d iterations without fully converging.\n", max_iters);
}


void GrayImage::complete_solve(const float * d) {
	for(i=1;i<N;i++) {
		data[i] = d[i]-d[i-1]+N*data[i-1];
		data[i] /= (float)N;
	}
}

void GrayImage::post_solve(const ColorImage &s) {
	float error=0;
	for(i=0;i<N;i++) 
		error+=data[i]-(s.data)[i].l;
	error/=N;
	for( i=0;i<N;i++) data[i]=data[i]-error;
}


// Prints how to run the progam.
static void usage() {
	printf("Usage: color2gray <image.ppm | name> [-theta deg] [-alpha a] [-r mu] [-q colors]\n"
		"	-theta	chroma axis in degrees (default 45)\n"
		"	-alpha	max contrast added by chroma (default 10)\n"
		"	-r		neighborhood radius mu; 0 = whole image (default)\n"
		"	-q		quantize to about this many colors for the whole-image solve;\n"
		"			-q 0 forces the exact (slow) solve\n");
}

// Returns false on a bad argument. Sets *q_given if the user passed -q.
static bool parse_args(int argc, char **argv, bool *q_given) {
	for(int i=2; i<argc; i++) {
		if(i+1 >= argc) {	// every option needs a value after it
			printf("option %s is missing a value\n", argv[i]);
			return false;
		}
		if (!strcmp(argv[i], "-theta"))			theta	= atof(argv[++i]) * d2r;
		else if (!strcmp(argv[i], "-alpha"))	alpha	= atof(argv[++i]);
		else if (!strcmp(argv[i], "-r"))		r		= atoi(argv[++i]);
		else if (!strcmp(argv[i], "-q")) {
			q_colors = atoi(argv[++i]);
			quantize = q_colors > 0;
			*q_given = true;
		}
		else {
			printf("%s is not a valid option\n", argv[i]);
			return false;
		}
	}
	return true;
}

// Reads one line; returns the default if the user just presses Enter.
static std::string ask(const char *question, const std::string &def) {
	std::cout << question << " [" << def << "]: ";
	std::string line;
	if(!std::getline(std::cin, line) || line.empty()) return def;
	return line;
}

// "images/input/car.ppm" -> "car"
static std::string base_name(const std::string &path) {
	size_t slash = path.find_last_of("/\\");
	std::string b = (slash == std::string::npos) ? path : path.substr(slash + 1);
	size_t dot = b.find_last_of('.');
	return (dot == std::string::npos) ? b : b.substr(0, dot);
}


int main(int argc, char * argv[]) {

	//----------------------------------------------edits
	
	std::string input;
	bool q_given = false;

	if(argc >= 2) {
		// command-line mode: color2gray car -theta 45 -alpha 1o -r 0;
		input = argv[1];
		if(!parse_args(argc, argv, &q_given)) { usage(); return 1; }
	}
	else {
		// prompt mode (e.g. pressing F5 in Visual Studio)
		usage();
		input = ask("Input file name inside images/input", "car");
		theta = atof(ask("theta (degrees)", "45").c_str()) * d2r;
		alpha = atof(ask("alpha", "10").c_str());
		r = atoi(ask("mu / neighborhood radius (0 = whole image)", "0").c_str());
	}

	// "car" means images/input/car.ppm; anything with a folder or extension is used as given.
	std::string fname = input;
	if(input.find_first_of("/\\.") == std::string::npos)
		fname = "images/input/" + input + ".ppm";

	cos_theta = cos(theta);
	sin_theta = sin(theta);

	// load the image
	ColorImage source;
	if(!source.load(fname.c_str())) return 1;

	// The whole-imgae solve compares every pair of pixels (N^2 work):
	// about 3 s for 125x125, but hours for 1000x769. Quantize big images unless told not to.
	if(r == 0 && !q_given && source.N > 40000) {
		quantize = true;
		printf("large image (%d pixels): using quantitization with %d colors (pass -q 0 to disable).\n",
			source.N, q_colors);
	}
	
	//print out an informative message.
	printf("Executing color2gray on \"%s\" with alpha=%.2f, theta=%.1f, ", fname.c_str(), alpha, theta*r2d);
	if(r==0) printf("mu=whole image%s\n", quantize ? " (quantized)" : "");
	else	 printf("mu=%d\n", r);

	// Parameters go in the file names so experiments don't overwrite each other.
	char params[128];
	if(r == 0) snprintf(params, sizeof(params), "t%.0f_a%.0f_muFULL%s", theta*r2d, alpha, quantize ? "_q" : "");
	else	   snprintf(params, sizeof(params), "t%.0f_a%.0f_mu%d", theta*r2d, alpha, r);
	std::string base = base_name(fname);
	std::string outname	= "images/output/out_" + base + "_" + params + ".ppm";
	std::string outname_color = "images/output/outC_" + base + "_" + params + ".ppm";
	std::string outname_base = "images/output/base_" + base + ".ppm";

	GrayImage dest(source);

	clock_t start = clock();	

	//solve, either using the complete case or the neighboorhod case.
	float *d;
	if(r) { 
		d = source.r_calc_d(r);
		dest.r_solve(d,r);
	}
	else {
		if(quantize) source.quantize_colors(q_colors);
		d = source.calc_d();
		dest.complete_solve(d);
	}
	dest.post_solve(source);

	clock_t end = clock();

	printf("\nc2g completed in %.03f seconds.\n",(end-start)/(float)CLOCKS_PER_SEC);

	dest.save(outname.c_str());
	dest.saveColor(outname_color.c_str(), source);
	source.save_baseline(outname_base.c_str());
	printf("wrote:\n  %s   (Color2Gray)\n  %s   (Color2Gray + original color)\n  %s   (standard grayscale, for comparison)\n",
		outname.c_str(), outname_color.c_str(), outname_base.c_str());

	delete [] d;
	source.clean();
		
	return 0;
	//----------------------------------------------end of edits
}

float ColorImage::calc_delta(int i, int j) const {
	const amy_lab &a = data[i];
	const amy_lab &b = data[j];

	float dL=a.l-b.l;
	float dC= crunch(sqrt(sq(a.a-b.a)+sq(a.b-b.b)));

	if(fabsf(dL)>dC) return dL;
	return dC*(  (cos_theta*(a.a-b.a) + sin_theta*(a.b-b.b)) > 0 ? 1 : -1);
}


float ColorImage::calc_qdelta(int i, int p) const {
	const amy_lab &a = data[i];
	const amy_lab &b = qdata[p].first;

	float dL=a.l-b.l;
	float dC= crunch(sqrt(sq(a.a-b.a)+sq(a.b-b.b)));

	if(fabsf(dL)>dC) return qdata[p].second*dL;
	return qdata[p].second*dC*(  (cos_theta*(a.a-b.a) + sin_theta*(a.b-b.b)) > 0 ? 1 : -1);
}
