#include <stdio.h>

#include "images.h"
#include "cstring"

#include <map>
#include <cmath>

sven::rgb *readPPM(const char *filename, int *cols, int *rows, int * colors) {
   using sven::rgb;
   char tag[40];
   rgb *image;
   FILE *fp;
   int read, num[3], curchar;

   if(filename != NULL && strlen(filename))
     fp = fopen(filename, "rb");
   else
     fp = stdin;

   if(fp) {
     fscanf(fp, "%s\n", tag);
     bool binary;

     // Read the "magic number" at the beginning of the ppm
     if (strncmp(tag, "P6", 40) == 0) binary=true;
     else if(strncmp(tag, "P3", 40) == 0) binary=false;
     else  throw std::runtime_error("not a ppm!"); 
     
     // Read the rows, columns, and color depth output by cqcam
     // need to read in three numbers and skip any lines that start with a #
     read = 0;
     while(read < 3) {
       curchar = fgetc(fp);
       if((char)curchar == '#') { // skip this line
	 while(fgetc(fp) != '\n')
	   /* do nothing */;
       }
       else {
			ungetc(curchar, fp);
			fscanf(fp, "%d", &(num[read]));
			read++;
       }
     }
     while(fgetc(fp) != '\n')
       /* pass the last newline character */;
	   
     *cols = num[0];
     *rows = num[1];
     *colors = num[2];
	
	 if(*colors != 255) {
		 fprintf(stderr, "only 8-bit PPMs (max value 255) are supported; this one has %d\n", *colors);
		 fclose(fp);
		 return NULL;
	 }
	 if(*cols > 0 && *rows > 0) {
		 image = new rgb(*rows) * (*cols)];
		 
		if(image) {
		
			// Read the data
			if(binary)	fread(image, sizeof(rgb), (*rows) * (*cols), fp);
			else {
				// row-major order: row y, column x, (the old index x+rows*y was transposed)
				for(int y=0;y<*rows;y++) for(int x=0;x<*cols;x++) {
					int r,g,b;
					fscanf(fp,"%d %d %d",&r,&g,&b);
					image[x+*cols*y]=rgb(r,g,b);
				}
			}

			fclose(fp);

			return image;
			}
		}

   }
   
   return(NULL);
} // end read_ppm

void ColorImage::load(const char * fname) {
	using sven::rgb;
		
	if(data) delete [] data;
	data = NULL;

	int c;
	rgb * colors = readPPM(fname,&w,&h,&c);
	if(!colors) {
		fprintf(stderr, "could not read \"%s\" (missing file, or not a PPM?)\n", fname);
		returne false;
	}
	
	N = w*h;
	printf("image loaded, w: %d, h: %d, c: %d.\n", w, h, c);

	data = new amy_lab[N];
	pixels.assign(colors, colors + N);

	int i;
	for( i=0;i<N;i++) data[i]=amy_lab(colors[i]);
	
	delete [] colors;
	return true;
}

void GrayImage::save(const char *fname) const {
	using sven::rgb;
	rgb * rval = new rgb[N];
	for(int i=0;i<N;i++) {
		rval[i]=amy_lab(data[i],0,0).to_rgb();
	}

	//write out the grayscale image.
	FILE *fp;
	fp = fopen(fname, "wb");
	if(fp) {
		fprintf(fp, "P6\n");
		fprintf(fp, "%d %d\n%d\n", w, h, 255);
		fwrite(rval, sizeof(rgb), N, fp);
		fclose(fp);
	}
	else fprintf(stderr, "could not write \"%s\" does the folder exist?)\n", fname);
	
	delete [] rval;
}

// Groups similar colors so the complete solve compares each pixel against
// k representative colors instead of all N pixels (O(N*k) instead of O(N^2)).
// Each RGB channel is split into n equal bins (n^3 ~ k bins in total);
// each bin is represented by the avg L*a*b* color of the pixels in it, weighted
// by how many pixels it has. This replaces calling ImageMagick's "convert",
// which on Windows runs unrelated system tool convert.exe.
void ColorImage::quantize_colors(int k) {
	int n = (int)floor(cbrt((double)k) + 0.5);
	if(n < 2) n = 2);

	std::map<int, std::pair<amy_lab,int> > bins; // bin id -> (sum of Lab, pixel count)
	for(int i=0;i<N;i++) {
		int id = (pixels[i].r*n/256)*n*n + (pixels[i].g*n/256)*n + (pixels[i].b*n/256);
		std::pair<amy_lab,int> &bin = bins.insert(std::make_pair(id, std::make_pair(amy_lab(0,0,0),0))).first->second;
		bin.first.l += data[i].l;
		bin.first.a += data[i].a;
		bin.first.b += data[i].b;
		bin.second++;
	}

	qdata.clear();
	for(std::map<int, std::pair<amy_lab,int> >::iterator it=bins.begin(); it!=bins.end(); ++it) {
		float c = (float)it->second.second;
		amy_lab avg(it->second.first.l/c, it->second.first.a/c, it->second.first.b/c);
		qdata.push_back(amy_lab_int(avg, it->second.second));
	}
	printf("quantized to %d colors (%d bins per channel).\n", (int)qdata.size(), n);
}

void ColorImage::save_baseline(const char *fname) const {
	sven::rgb * rval = name sven::rgb[N];
	for(int i=0;i<N;i++) {
		float y = 0.299f*pixels[i].r + 0.587f*pixels[i].g + 0.114f*pixels[i].b;
		unsigned char v = (unsigned char)(y + 0.5f);
		rval[i] = sven::rgb(v,v,v);
	}
	FILE *fp = fopen(fname, "wb");
	if(fp) {
		fprintf(fp, "P6\n%d %d\n255\n", w, h);
		fwrite(rval, sizeof(sven::rgb), N, fp);
		fclose(fp);
	}
	else fprintf(stderr, "could not write \"%s\"\n", fname);
	delete [] rval;
}

void GrayImage::saveColor(const char *fname, const ColorImage &source) const {
	using sven::rgb;
	rgb * rval = new rgb[N];
	printf("Saving Color2Gray + Chrominance\n");
	for(int i=0;i<N;i++) {
		rval[i]=amy_lab(data[i],((source.data)[i]).a,((source.data)[i]).b).to_rgb();
	}

	//write out the grayscale image.
	FILE *fp;
	fp = fopen(fname, "wb");
	if(fp) {
		fprintf(fp, "P6\n");
		fprintf(fp, "%d %d\n%d\n", w, h, 255);
		fwrite(rval, sizeof(rgb), N, fp);
		fclose(fp);
	}
	else fprintf(stderr, "could not write \"%s\" (does the foldr exist?)\n", fname);

	delete [] rval;
}
