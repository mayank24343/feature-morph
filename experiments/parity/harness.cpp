// Reads: n_lines, then n lines "rpx rpy rqx rqy tpx tpy tqx tqy", then a b p, then m points; prints mapped points.
#include <cstdio>
#include <vector>
#include "morph/MultiLineWarpMath.h"
using namespace morph;
int main(){ int n; if(scanf("%d",&n)!=1) return 1; std::vector<FeatureLinePair> L(n);
 for(auto& l:L){ scanf("%f %f %f %f %f %f %f %f",&l.source.p.x,&l.source.p.y,&l.source.q.x,&l.source.q.y,
   &l.destination.p.x,&l.destination.p.y,&l.destination.q.x,&l.destination.q.y);}
 float a,b,p; int m; scanf("%f %f %f %d",&a,&b,&p,&m);
 for(int i=0;i<m;i++){ float x,y; scanf("%f %f",&x,&y); glm::vec2 r=MultiLineWarpMath::mapOutputToInput({x,y},L,a,b,p); printf("%.6f %.6f\n",r.x,r.y);} }
