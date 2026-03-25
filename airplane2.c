#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/*----------------------------------------------
 * 宏定义部分（编译器预处理指令）
 *--------------------------------------------*/
#define MAX_CITIES 20  // 最大支持城市数量（网页6建议邻接矩阵大小限制）
#define INF INT_MAX    // 使用int类型最大值表示无穷大（网页7中Dijkstra算法的标准初始化方式）

/*----------------------------------------------
 * 边权结构体（航班路径属性）
 * 参考网页3和网页5的航线数据结构设计
 *--------------------------------------------*/
typedef struct {
    int distance;  // 物理距离（公里），对应邻接矩阵的边权值（网页6中Dijkstra权值类型）
    int time;      // 飞行时间（分钟），可支持时间最短路径查询（网页7应用场景）
    int price;     // 机票价格（元），支持最低票价路径查询（网页2订票系统类似设计）
} EdgeWeight;    //权重

/*----------------------------------------------
 * 城市节点信息结构体 
 * 参考网页1和网页4的民航系统数据结构
 *--------------------------------------------*/
typedef struct {
    char name[30];      // 城市全称（如"北京"）
    char code[4];       // IATA机场代码（3字母，如PEK）
    char description[100];// 城市简介（网页2中的描述字段类似设计）
} City;   //点=城市

/*----------------------------------------------
 * 图结构（邻接矩阵实现）
 * 结合网页6的邻接矩阵和网页5的航班系统设计
 *--------------------------------------------*/
typedef struct {
    City cities[MAX_CITIES];      // 点     顶点数组存储城市信息（网页3节点存储方案）
    EdgeWeight matrix[MAX_CITIES][MAX_CITIES]; // 权重      邻接矩阵存储航班信息（网页6的矩阵实现）
    int numCities;                // 点的数量       当前已录入城市数量（动态管理计数器）
} FlightGraph;

/*----------------------------------------------
 * 图初始化函数
 * 参考网页6的Dijkstra算法邻接矩阵初始化逻辑
 *--------------------------------------------*/
void initGraph(FlightGraph *g) {     //图 初始化
    g->numCities = 0;  // 初始 0个城市
    
    // 双重循环初始化邻接矩阵
    for (int i = 0; i < MAX_CITIES; i++) {
        for (int j = 0; j < MAX_CITIES; j++) {
            // 初始化所有边权为无穷大（网页6中Dijkstra算法的初始化要求）
            g->matrix[i][j].distance = INF;  // 修正点：结构体成员直接访问（解决之前版本错误）
            g->matrix[i][j].time = INF;      // 时间维度初始化
            g->matrix[i][j].price = INF;     // 价格维度初始化
        }
    }
}

//添加城市
int addCity(FlightGraph *g, City city) {
    if (g->numCities >= MAX_CITIES) return -1; // 容量检查[2](@ref)
    g->cities[g->numCities] = city;  // 将城市存入顶点数组[1](@ref)
    return g->numCities++;  // 返回当前索引后递增计数器[2](@ref)
}

//添加边
void addFlight(FlightGraph *g, int src, int dest, int distance, int time, int price) {
    g->matrix[src][dest].distance = distance; // 设置距离权重
    g->matrix[src][dest].time = time;         // 设置时间权重
    g->matrix[src][dest].price = price;       // 设置价格权重[4](@ref)

    // 无向图添加反向边（根据网页6建议）
    g->matrix[dest][src] = g->matrix[src][dest]; // 对称赋值[1,3](@ref)
}

void dijkstra(FlightGraph *g, int start, int *dist, int weightType) {
    int visited[MAX_CITIES] = {0}; // 初始化 访问数组[6]
    
    // 初始化距离数组（根据权重类型选择）
    for (int i = 0; i < g->numCities; i++) {
        switch(weightType) {
            case 1: dist[i] = g->matrix[start][i].distance; break; // 里程最短
            case 2: dist[i] = g->matrix[start][i].time; break;     // 时间最短
            case 3: dist[i] = g->matrix[start][i].price; break;   // 价格最低[8](@ref)
        }
    }
    dist[start] = 0;          // 起点到自身距离为0
    visited[start] = 1;        // 标记起点已访问

    // 主循环（n-1次迭代）
    for (int count = 0; count < g->numCities-1; count++) {
        int min = INF, u = -1;
        // 查找当前未访问节点中的最小距离顶点
        for (int v = 0; v < g->numCities; v++) {
            if (!visited[v] && dist[v] < min) {
                min = dist[v];
                u = v;  // u为当前最短路径顶点[6](@ref)
            }
        }
        if (u == -1) break; // 剩余顶点不可达时终止
        visited[u] = 1;     // 标记该顶点已访问

        // 松弛操作：更新邻接顶点距离
        for (int v = 0; v < g->numCities; v++) {
            int weight;
            switch(weightType) {  // 动态选择权重维度
                case 1: weight = g->matrix[u][v].distance; break;
                case 2: weight = g->matrix[u][v].time; break;
                case 3: weight = g->matrix[u][v].price; break;
            }
            
            // 松弛条件判断
            if (!visited[v] && weight != INF && dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight; // 更新最短路径[7](@ref)
            }
        }
    }
}

// 显示所有城市信息
void displayCities(FlightGraph *g) {
    // 打印表头
    printf("\n%-5s%-10s%-8s%-30s\n", "No.", "Code", "Name", "Description");
    // 遍历所有城市并打印信息
    for (int i = 0; i < g->numCities; i++) {
        printf("%-5d%-10s%-8s%-30s\n", i+1, g->cities[i].code, g->cities[i].name, g->cities[i].description);
    }
}

// 查询城市信息（新增功能）
void queryCity(FlightGraph *g, char *code) {
    // 遍历所有城市
    for (int i = 0; i < g->numCities; i++) {
        // 比较城市代码
        if (strcmp(g->cities[i].code, code) == 0) {
            // 打印城市信息
            printf("\n城市名称：%s\n代码：%s\n简介：%s\n",g->cities[i].name, g->cities[i].code,g->cities[i].description);
            return;
        }
    }
    // 未找到城市 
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
    
    // 用户交互循环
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