// verify <ratioIdx> <attack> <release> <in.f32> <out.f32>   (mono in, duplicated to stereo; writes left)
#include "../Source/Clone1176Core.h"
#include <cstdio>
#include <vector>
int main(int argc, char** argv)
{
    using namespace clone1176;
    const int ratio = atoi(argv[1]); const double a = atof(argv[2]), r = atof(argv[3]);
    FILE* f = fopen(argv[4], "rb"); std::vector<float> x; float t;
    while (fread(&t, 4, 1, f) == 1) x.push_back(t);
    fclose(f);
    Core c; c.setRatio(ratio); c.setTimes(a, r); c.prepare(96000.0);
    const double in = std::pow(10.0, taperDb(kInputTaperDb, 0.5) / 20.0);
    const double out = std::pow(10.0, taperDb(kOutputTaperDb, 0.625) / 20.0);
    std::vector<float> y(x.size());
    for (size_t i = 0; i < x.size(); ++i) { double fr[2] = { x[i], x[i] }; c.processFrame(fr, 2, in, out); y[i] = (float) fr[0]; }
    FILE* o = fopen(argv[5], "wb"); fwrite(y.data(), 4, y.size(), o); fclose(o);
}
