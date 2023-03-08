#pragma once
#include <vector>
#include <functional>

struct RCEdge { int u,v; double R, C; };

struct RCTree {
  int n;
  std::vector<std::vector<int>> adj;
  std::vector<RCEdge> edges;
  std::vector<double> cap_at, delay, subtreeC;
  int root;

  void compute_elmore() {
    subtreeC.assign(n,0.0); delay.assign(n,0.0);
    std::function<void(int,int)> post = [&](int u, int p){
      double sumC = cap_at[u];
      for (int eid : adj[u]) {
        auto &e = edges[eid];
        int v = (e.u==u? e.v: e.u);
        if (v==p) continue;
        post(v,u);
        sumC += subtreeC[v] + e.C;
      }
      subtreeC[u] = sumC;
    };
    std::function<void(int,int,double)> pre = [&](int u,int p,double parDelay){
      delay[u] = parDelay;
      for (int eid : adj[u]) {
        auto &e = edges[eid];
        int v = (e.u==u? e.v: e.u);
        if (v==p) continue;
        double childDelay = parDelay + e.R * (subtreeC[v] + 0.5*e.C);
        pre(v,u,childDelay);
      }
    };
    post(root,-1); pre(root,-1,0.0);
  }
};
