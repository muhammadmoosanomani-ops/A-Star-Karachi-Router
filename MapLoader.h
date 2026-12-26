#pragma once
#include "Graph.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <vector>

class MapLoader{
	private:
		static vector<string>splitCSV(const string& line){
			vector<string>tokens;
			
			stringstream ss(line);
			string item;
			
			while(getline(ss,item,',')){
				
				size_t start = item.find_first_not_of(" \t\r\n");
				size_t end = item.find_last_not_of(" \t\r\n");
				if(start == string::npos ){
					tokens.push_back("");
				} else {
					tokens.push_back(item.substr(start,end-start+1));
				}
			}
			return tokens;
		}
		
		public:
			
			static bool loadNodes(Graph& g, const string& filename){
				ifstream file(filename);
				
				if(!file.is_open()){
					cerr << "[MapLoader] Error: Could not open " << filename << "\n";
					return false;
				}
				
				string line;
				getline(file,line);
				
				while(getline(file,line)){
					if(line.empty()) continue;
					
					vector<string> cols = splitCSV(line);
					if(cols.size() < 4) continue;
					 
					  try {
                int id = stoi(cols[0]);
                double lat = stod(cols[1]);
                double lon = stod(cols[2]);
                string name = cols[3];
					 
					 g.addNode(id,lat,lon,name);
				} catch (const exception& e){
					cerr << "[MapLoader] Skipping malformed node row: "<< line << "\n";
				}
			}
			return true;
		}
		
			static bool loadEdges(Graph& g, const string& filename){
				ifstream file(filename);
				
				if(!file.is_open()){
						cerr << "[MapLoader] Error: Could not open " << filename << "\n";
					return false;
				}
				
					string line;
				getline(file,line);
				
				while(getline(file,line)){
				if(line.empty()) continue;
				vector<string> cols = splitCSV(line);
				if(cols.size() < 4) continue;
				
				try {
					int from = stoi(cols[0]);
                int to = stoi(cols[1]);
                double dist = std::stod(cols[2]);
                double speed = std::stod(cols[3]);
                bool bidirectional = (cols.size() >= 5) ? (stoi(cols[4]) == 0) : true;
			g.addEdge(from, to, dist, speed, bidirectional);
				} catch (const exception& e) {
                cerr << "[MapLoader] Skipping malformed edge row: " << line << "\n";
            }
				
				}
				return true;
				
			}
		
		static bool loadFromCSV(Graph& g, const string& nodesFile, const string& edgesFile){
			return loadNodes(g,nodesFile) && loadEdges(g,edgesFile);
		}
};
