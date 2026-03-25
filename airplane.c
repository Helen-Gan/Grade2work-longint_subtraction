#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_CITIES 20  // 最大城市数量
#define INF INT_MAX    // 无穷大

// 边权结构体（里程、时间、价格）
typedef struct {
    int distance;  // 里程（公里）
    int time;      // 时间（分钟）
    int price;     // 价格（元）
} EdgeWeight;

// 城市信息结构体
typedef struct {
    char name[30];      // 城市名称
    char code[4];       // 城市代号（3字母）
    char description[100];// 简介
} City;

// 图结构（邻接矩阵）
typedef struct {
    City cities[MAX_CITIES];      // 顶点数组
    EdgeWeight matrix[MAX_CITIES][MAX_CITIES]; // 邻接矩阵
    int numCities;                // 当前城市数量
} FlightGraph;

// 初始化图
void initGraph(FlightGraph *g) {
    g->numCities = 0;
    for (int i = 0; i < MAX_CITIES; i++) {
        for (int j = 0; j < MAX_CITIES; j++) {
            g->matrix[i][j].distance = INF;  // 修正点1：结构体成员访问
            g->matrix[i][j].time = INF;
            g->matrix[i][j].price = INF;
        }
    }
}

// 添加城市
int addCity(FlightGraph *g, City city) {
    if (g->numCities >= MAX_CITIES) return -1;
    g->cities[g->numCities] = city;
    return g->numCities++;
}

// 添加航班路线
void addFlight(FlightGraph *g, int src, int dest, 
               int distance, int time, int price) {
    g->matrix[src][dest].distance = distance;
    g->matrix[src][dest].time = time;
    g->matrix[src][dest].price = price;
    // 无向图添加反向边（根据网页6建议）
    g->matrix[dest][src] = g->matrix[src][dest];
}

// Dijkstra算法实现（根据权重类型）
void dijkstra(FlightGraph *g, int start, int *dist, int weightType) {
    int visited[MAX_CITIES] = {0};
    
    // 初始化距离数组
    for (int i = 0; i < g->numCities; i++) {
        switch(weightType) {
            case 1: dist[i] = g->matrix[start][i].distance; break;
            case 2: dist[i] = g->matrix[start][i].time; break;
            case 3: dist[i] = g->matrix[start][i].price; break;
        }
    }
    
    dist[start] = 0;
    visited[start] = 1;
    
    for (int count = 0; count < g->numCities-1; count++) {
        int min = INF, u = -1;
        // 查找最小距离顶点
        for (int v = 0; v < g->numCities; v++) {
            if (!visited[v] && dist[v] < min) {
                min = dist[v];
                u = v;
            }
        }
        if (u == -1) break;
        visited[u] = 1;
        
        // 更新邻接顶点距离
        for (int v = 0; v < g->numCities; v++) {
            int weight;
            switch(weightType) {
                case 1: weight = g->matrix[u][v].distance; break;
                case 2: weight = g->matrix[u][v].time; break;
                case 3: weight = g->matrix[u][v].price; break;
            }
            
            if (!visited[v] && weight != INF && 
                dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
            }
        }
    }
}

// 显示所有城市信息
void displayCities(FlightGraph *g) {
    printf("\n%-5s%-10s%-8s%-30s\n", "No.", "Code", "Name", "Description");
    for (int i = 0; i < g->numCities; i++) {
        printf("%-5d%-10s%-8s%-30s\n", 
              i+1, g->cities[i].code, 
              g->cities[i].name, g->cities[i].description);
    }
}

// 查询城市信息（新增功能）
void queryCity(FlightGraph *g, char *code) {
    for (int i = 0; i < g->numCities; i++) {
        if (strcmp(g->cities[i].code, code) == 0) {
            printf("\n城市名称：%s\n代码：%s\n简介：%s\n",
                  g->cities[i].name, g->cities[i].code, 
                  g->cities[i].description);
            return;
        }
    }
    printf("未找到该城市！\n");
}

int main() {
    FlightGraph g;
    initGraph(&g);
    
    // 测试数据（包含10个城市）
    addCity(&g, (City){"北京", "BJS", "中国首都"});
    addCity(&g, (City){"上海", "SHA", "中国经济中心"});
    addCity(&g, (City){"广州", "CAN", "南方重要城市"});
    addCity(&g, (City){"成都", "CTU", "天府之国"});
    addCity(&g, (City){"深圳", "SZX", "科技之都"});
    addCity(&g, (City){"武汉", "WUH", "九省通衢"});
    addCity(&g, (City){"西安", "XIY", "千年古都"});
    addCity(&g, (City){"重庆", "CKG", "山城雾都"});
    addCity(&g, (City){"杭州", "HGH", "电子商务中心"});
    addCity(&g, (City){"南京", "NKG", "六朝古都"});

    // 测试航线（含不同权重）
    addFlight(&g, 0,1, 1088,120,600);   // 北京-上海
    addFlight(&g, 0,2, 2000,180,1200); // 北京-广州
    addFlight(&g, 1,3, 1780,150,800);  // 上海-成都
    addFlight(&g, 2,4, 147,80,500);    // 广州-深圳（短途）
    addFlight(&g, 3,5, 880,100,400);    // 成都-武汉
    addFlight(&g, 5,6, 740,110,350);   // 武汉-西安
    addFlight(&g, 6,7, 680,95,320);     // 西安-重庆
    addFlight(&g, 7,8, 1250,130,550);  // 重庆-杭州
    addFlight(&g, 8,9, 280,45,200);    // 杭州-南京
    
    int choice;
    do {
        printf("\n民航售票查询系统\n");
        printf("1. 显示所有城市\n");
        printf("2. 查询城市信息\n");
        printf("3. 路径查询\n");
        printf("4. 退出\n");
        printf("请选择操作：");
        scanf("%d", &choice);
        
        switch(choice) {
            case 1: 
                displayCities(&g); 
                break;
            case 2: {
                char code[4];
                printf("输入城市代码：");
                scanf("%s", code);
                queryCity(&g, code);
                break;
            }
            case 3: {
                int src, dest, type;
                printf("请输入出发城市编号：");
                scanf("%d", &src);
                printf("请输入目的城市编号：");
                scanf("%d", &dest);
                printf("请选择查询类型（1.最短里程 2.最短时间 3.最低价格）：");
                scanf("%d", &type);
                
                int dist[MAX_CITIES];
                dijkstra(&g, src-1, dist, type);
                
                if (dist[dest-1] != INF) {
                    char *types[] = {"里程", "时间", "价格"};
                    printf("\n最优%s：%d %s\n", types[type-1], dist[dest-1],
                          (type==1)?"公里":(type==2)?"分钟":"元");
                } else {
                    printf("无直达航线，建议中转\n");
                }
                break;
            }
        }
    } while(choice != 4);
    
    return 0;
}