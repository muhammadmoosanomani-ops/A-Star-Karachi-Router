#pragma once 
#include<iostream>
#include<vector>
#include<cmath>
#include<limits>
#include<unordered_map>
#include<algorithm>
#include<queue>
#include<string>
using namespace std;

struct EDGE{
	int to;
	double distance;
	double speed_limit;
	bool is_one_way = false;
	bool is_closed = false;
	
	double get_travel_time() const {
	if(is_closed || speed_limit <= 0.0){
		return std::numeric_limits<double>::infinity();
	}
	return distance/speed_limit;
	}
};
struct NODE{

	int id; double lat; double lon; string name;
	 vector<EDGE> neighbours;

	void add_edge(int destination_id, double dist, double speed, bool one_way=false){
			neighbours.push_back(EDGE{destination_id,dist,speed,one_way,false});
	}
	
	double distance_to(const NODE& other) const {
		constexpr double EARTH_RADIUS_KM = 6371.0;
		constexpr double DEG_TO_RAD = 3.14159265358979323846 / 180.0;
		double lat1 = lat * DEG_TO_RAD;
    	double lat2 = other.lat * DEG_TO_RAD;
		double d_lat = (other.lat - lat) * DEG_TO_RAD;
		double d_lon = (other.lon - lon) * DEG_TO_RAD;

		double a=sin(d_lat/2.0) * sin(d_lat/2.0) +
				cos(lat1) * cos(lat2) * sin(d_lon/2.0) * sin(d_lon / 2.0);
		a=std::clamp(a,0.0,1.0);
		double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));

		return EARTH_RADIUS_KM * c;

	}
	
};


struct Graph{
	unordered_map<int,NODE>nodes;
	
	void addNode(int id, double lat, double lon, string name=""){
		nodes[id]=NODE{id,lat,lon,name,{}};
	}
	
	void addEdge(int from, int to, double dist, double speed,bool bidirectional = false){
			if(nodes.find(from) == nodes.end() || nodes.find(to) == nodes.end()){
				return;
			}
			bool one_way=!bidirectional;//0 for 2 way 
			nodes[from].add_edge(to,dist,speed,one_way);
			if(bidirectional){
				nodes[to].add_edge(from,dist,speed,false);
			}
	}
	
	const vector<EDGE>& getNeighbours(int id )const {
	static const vector<EDGE> empty_list;
	auto it=nodes.find(id);
	if(it != nodes.end()){
		return it->second.neighbours;
	}
	return empty_list;
	}
	
	vector<int> findRoute(int start_id, int end_id, bool fastest=true){
		if(nodes.find(start_id) == nodes.end() || nodes.find(end_id) == nodes.end()){
			return {};
		}
	
		static constexpr double MAX_SPEED_KMH=100.0;

		auto heuristic = [&](int u)-> double {
			double dist_km=nodes.at(u).distance_to(nodes.at(end_id));
			return fastest ? (dist_km / MAX_SPEED_KMH) : dist_km;
		};
		
		unordered_map<int,double>best_cost;
		unordered_map<int,int>parent;
		for(const auto& pair: nodes){
			best_cost[pair.first]=numeric_limits<double>::infinity();
		}
		
		using State= pair<double,int>;
		priority_queue<State,vector<State>,greater<State>>pq;
		best_cost[start_id]=0.0;
		pq.push({heuristic(start_id), start_id});
		
		while(!pq.empty()){
			auto [curr_f,u]=pq.top();
			pq.pop();
			
			if(u==end_id) break;
			if(curr_f > best_cost[u] + heuristic(u) + 1e-9) continue;
			
			for(const EDGE& edge : getNeighbours(u)){
				if (edge.is_closed) continue; 

				double weight = fastest ? edge.get_travel_time() : edge.distance;
				if (std::isinf(weight) || std::isnan(weight) || weight < 0.0) continue;
				
				double tentative_g= best_cost[u] + weight;

				if(tentative_g < best_cost[edge.to]){
					best_cost[edge.to] = tentative_g;
					parent[edge.to] = u;
					double f_score = tentative_g + heuristic(edge.to);
					pq.push({f_score,edge.to});
				}
				
			}
		}
		
		vector<int>path;
		if(std::isinf(best_cost[end_id])) return path;
		if(start_id == end_id) return {start_id};
		for(int at=end_id; at != start_id;){
			auto it=parent.find(at);
			if(it == parent.end()) return {};
			path.push_back(at);
			at = it->second;
		}
		
		path.push_back(start_id);
		reverse(path.begin(), path.end());
		return path;		
	}	
		
};



