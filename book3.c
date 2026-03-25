#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define M 3
#define LENGTH 50
#define FILENAME "library.dat"

/* 数据结构定义 */
typedef struct BorrowRecord {
    int borrowerId;
    time_t dueDate;
    struct BorrowRecord* next;
} BorrowRecord;

typedef struct Book {
    int number;
    char name[LENGTH];
    char author[LENGTH];
    int total;
    int current;
    BorrowRecord* borrowList;
} Book;

typedef struct BPlusNode {
    bool is_leaf;
    int keynum;
    int keys[M+1];
    
    union {
        struct BPlusNode* children[M+2];
        struct {
            struct BPlusNode* prev;
            struct BPlusNode* next;
            Book* books[M+1];
        };
    };
    struct BPlusNode* parent;   //结构体里面还要声明一个父节点指针吗？
} BPlusNode;

typedef struct BPlusTree {
    BPlusNode* root;         //B+树最主要的两个属性 根节点、首个叶子节点
    BPlusNode* first_leaf;   
} BPlusTree;

BPlusTree library_tree = {NULL, NULL};   //——结构体变量的初始化语法

/* 核心B+树操作 */

//新建一个新节点    //那叶子节点的链表在哪里建立实现？
BPlusNode* create_node(bool is_leaf) {   
    BPlusNode* node = calloc(1, sizeof(BPlusNode));
    node->is_leaf = is_leaf;
    node->keynum = 0;
    node->parent = NULL;
    return node;
}

//新节点插入、节点分裂、中间键值提升父节点  功能处理

//传入参数：B+树、“当前分裂节点的左半部分节点的指针”、“当前需插入键值”、“当前分裂节点的右半部分节点的指针”
//默认调用此函数时，节点需要分裂
//传进来的参数key，已经确认为 节点的“中间键值”
void insert_to_parent(BPlusTree *tree, BPlusNode *left, int key, BPlusNode *right) {
    
    BPlusNode *parent = left->parent;   //获取父节点
    
    if (!parent) {   //如果当前节点是根节点。  创建这个根节点的“空父节点”、“空左子树”，“空右子树”。
        BPlusNode *new_root = create_node(false);
        new_root->keys[0] = key;
        new_root->children[0] = left;    //这里执行的操作是，先虚拟分裂后的空父节点、空左孩子、空右孩子
        new_root->children[1] = right;   //把中间键值key直接加到 空父节点里。【分裂后，新父节点只有一个关键字key】
        new_root->keynum = 1;            //把新父节点重新变为树的根节点。
        left->parent = new_root;
        right->parent = new_root;
        tree->root = new_root;
        
        if (left->is_leaf) {            //左右孩子是叶子节点的话，维护一下叶子节点的链表结构。
            tree->first_leaf = left;
            left->next = right;
            right->prev = left;
        }
        return;             //总之完成：对根节点分裂，但因没有父节点，而进行的特殊处理。
    }

    //用循环完成对需插入位置的查找
    int pos = 0;
    while (pos < parent->keynum && key > parent->keys[pos]) pos++;

    //先处理父节点被插入key后的位置移动  为插入key留出空位
    //用循环不停地移动
    for (int i = parent->keynum; i > pos; i--) {
        parent->keys[i] = parent->keys[i-1];  //从后往前，把pos以及pos之后的所有关键字全部往左移动一位。
        parent->children[i+1] = parent->children[i];  // 子节点指针后移
    }
    parent->keys[pos] = key;          // 在父节点，腾出来的位置上，插入“中间关键字”
    parent->children[pos+1] = right;  // 在“孩子数组”的尾部，插入“右子节点指针/分裂后的新节点”
    parent->keynum++;                 // 插入后，父节点关键字个数+1
        
    /* 处理父节点超出了，需要再次分裂的情况 */
    if (parent->keynum > M) {                       // 如果“父节点关键字个数”超过M 了  
        BPlusNode* new_node = create_node(false);   // 先new一个“右子节点”
        int split_pos = M/2;                        // 算出“中间关键字位置的角标” 
        int promote_key = parent->keys[split_pos];  // 把“中间关键字”提出来
        
        /* 右子节点 数据迁移（后半部分） */
        new_node->keynum = M - split_pos;                            // 算出右子节点的关键字个数
        for (int i=0; i<new_node->keynum; i++) {
            new_node->keys[i] = parent->keys[split_pos+1+i];         // 从0到“右子节点关键字个数”，一个个遍历，把“关键字数组”重新建起来
            new_node->children[i] = parent->children[split_pos+1+i]; //我一直不懂，这个children结构体里面明明没有定义啊？为什么一直弄它啊？// 复制子节点指针
                                                                     //我知道了：从父节点摘出右子节点的“孩子指针”，重新建为“右子树-孩子指针数组”
            new_node->children[i]->parent = new_node;                //不明白为什么要特意强调一下孩子结点的父亲是右子节点？   // 更新子节点父指针
        }
        new_node->children[new_node->keynum] = parent->children[split_pos+1+new_node->keynum]; //处理一下右移之后，落下的最后一个孩子节点。
        
        parent->keynum = split_pos;      // 原父节点，变为“新父节点”的“左子树”
        // 新左子树/原父节点已经是和“父节点”连接的。 无需再额外连接。但是右子树需要。
        insert_to_parent(tree, parent, promote_key, new_node); //再次调用这个“父节点插入函数”，把中间值插入父节点，同上，重复处理父节点和各个子树的关系
                                                               // 递归
    }
}

void leaf_split(BPlusNode *old_node, BPlusTree *tree) {
    // 创建新叶子节点（create_node参数true表示叶子节点）
    BPlusNode* new_node = create_node(true);
    // 计算分裂位置（旧节点保留前半部分，新节点持有后半部分）
    int split_pos = (M+1)/2;

    // 将旧节点后半部分数据迁移到新节点
    for(int i=split_pos; i<=M; i++) {
        new_node->books[i-split_pos] = old_node->books[i]; // 转移书籍对象指针
        new_node->keys[i-split_pos] = old_node->keys[i];   // 转移键值
        old_node->books[i] = NULL;        // 清空旧节点对应槽位（避免悬空指针）
    }
    // 更新节点键值数量（新节点获得后半部分，旧节点保留前半部分）
    new_node->keynum = M - split_pos + 1;  // +1包含分裂点的数据
    old_node->keynum = split_pos;          // 旧节点容量缩减
    
    // 维护叶子节点双向链表关系[6](@ref)
    new_node->prev = old_node;             // 新节点前驱指向旧节点
    new_node->next = old_node->next;        // 新节点后继继承旧节点的原后继
    if(old_node->next) old_node->next->prev = new_node; // 更新旧节点后继的前驱指针
    old_node->next = new_node;             // 旧节点后继指向新节点

    // 将新节点的第一个键值提升到父节点（触发父节点结构调整）
    insert_to_parent(tree, old_node, new_node->keys[0], new_node);
}

void bplus_insert(BPlusTree *tree, Book *book) {  //往b+树里面添加图书数据
                                                   
    int key = book->number;   //关键字是书号
    
    /* 空树初始化 */
    if (!tree->root) {
        tree->root = create_node(true);    // 创建根节点（标记为叶子节点）
        tree->first_leaf = tree->root;     // 设置首个叶子节点指针（用于顺序遍历）
    }
    
    BPlusNode *node = tree->root;   //从根节点开始往下找

    //找非叶子节点位置
    while (!node->is_leaf) {              // 逐层向下查找直到叶子节点[3,8](@ref)
        int i = 0;
        while (i < node->keynum && key >= node->keys[i]) i++;  // 找到第一个不小于当前键的位置（内部节点查找逻辑）
        node = node->children[i];         //提取该非叶子节点的孩子指针  
    }
    
    //用上面的方法是因为 找得快
  
    //找非叶子节点的孩子指针=即叶子结点里，待插入“图书数据”的位置
    int pos = 0;
    // 找到对应的位置
    while (pos < node->keynum && key > node->keys[pos]) pos++;
    
    //如果要插入的这个书，已经存在
    //只需要更改当前总库存属性  
    if (pos < node->keynum && node->keys[pos] == key) {
        node->books[pos]->total++;        // 总库存+1
        node->books[pos]->current++;       // 当前可借数量+1
        free(book);                        // 释放新创建的书对象（避免内存泄漏）
        return;                           // 提前返回（无需分裂）
    }

    /* 插入新键值 */

    //如果要插入的这个书不存在
    for (int i = node->keynum; i > pos; i--) {
        node->keys[i] = node->keys[i-1];   // 后移键数组腾出位置
        node->books[i] = node->books[i-1]; // 后移书籍指针数组
    }
    node->keys[pos] = key;                 // 插入新键
    node->books[pos] = book;              // 插入书籍对象指针
    node->keynum++;                       // 更新节点键数量
    
    /* 节点分裂检查 */
    if (node->keynum > M) {               // 超过最大容量（M阶B+树）
        leaf_split(node, tree);           // 调用叶子节点分裂函数
    }
}

//删除指定位置的“键值对”
void remove_entry(BPlusNode* node, int index) {  //已知节点和角标
    for(int i=index; i<node->keynum-1; i++) {   //从当前位置往后遍历
        node->keys[i] = node->keys[i+1];       // 后移键值数组（覆盖删除位置）
        node->books[i] = node->books[i+1];    // 后移书籍指针数组（保持数据连续性）
    }
    node->keynum--; // 更新节点中键值数量计数器（相当于逻辑删除最后一个重复元素）
    //最后一位数据没有变，只是被keynum忽略了而已
}

//自动调整平衡树结构
void adjust_tree(BPlusTree* tree, BPlusNode* node) {   //当键值小于最低值时，
    
    if (node->keynum >= (M+1)/2 || node == tree->root) return;  // 检查节点是否满足最小键数量要求（m/2 向上取整）或是否为根节点

    //当键值小于最低值时，
    BPlusNode* parent = node->parent;      // 获取父节点
    int index = 0;
    while (parent->children[index] != node) index++; // 查找当前节点在父节点中的索引
    
    //向右兄弟节点借元素
    BPlusNode* sibling;
    //当前位置所在节点的关键字 是不是只剩一个了
    int use_right = (index == 0) ? 1 : 0;  // 选择右兄弟策略标志（首个子节点只能用右兄弟）
    
    if (use_right) { // 右兄弟处理分支
        if (index >= parent->keynum) return;
        sibling = parent->children[index+1]; // 获取右兄弟节点的第一个节点
        if (sibling->keynum > (M+1)/2) {    // 检查右兄弟是否可借元素
            // 从右兄弟借首元素
            node->keys[node->keynum] = sibling->keys[0];    //让左节点的最后一个元素 变为右节点的第一个元素
            node->books[node->keynum] = sibling->books[0];   //同理，图书数据变为第一个数据
            node->keynum++;                 //左节点关键字个数加1
            remove_entry(sibling, 0);       // 移除右兄弟节点首元素
            parent->keys[index] = sibling->keys[0]; // 更新父节点分隔键
            return;
        }
    } else {          // 左兄弟处理分支
        if (index == 0) return;
        sibling = parent->children[index-1]; // 获取左兄弟节点
        if (sibling->keynum > (M+1)/2) {    // 检查左兄弟是否可借元素
            // 从左兄弟借末元素
            for(int i=node->keynum; i>0; i--) { // 右移当前节点元素
                node->keys[i] = node->keys[i-1];
                node->books[i] = node->books[i-1];
            }
            node->keys[0] = sibling->keys[sibling->keynum-1];
            node->books[0] = sibling->books[sibling->keynum-1];
            node->keynum++;
            remove_entry(sibling, sibling->keynum-1); // 移除兄弟节点末元素
            parent->keys[index-1] = node->keys[0];    // 更新父节点分隔键
            return;
        }
    }
    
    // 节点合并操作（无法借元素时）
    //左节点元素少，右节点又没有可借的元素
    if (use_right) { // 左节点与右兄弟合并
        for(int i=0; i<sibling->keynum; i++) {  //只要i小于右节点的元素个数   // 合并右兄弟所有元素
            node->keys[node->keynum+i] = sibling->keys[i];   //左节点元素数组，不停地加右节点的关键字
            node->books[node->keynum+i] = sibling->books[i];  //图书数据 数组 同理
        }
        node->keynum += sibling->keynum;     //元素个数相加
        node->next = sibling->next;            // 现在讨论的节点  肯定都是叶子节点   维护叶子节点链表[8](@ref)
        if(sibling->next) sibling->next->prev = node;     //如果后继已知存在连接好前驱
        remove_entry(parent, index);           // 移除父节点对应键   //因为合并类了嘛，其中一个用于“分割区间的中间键值”就已经不需要了！
        free(sibling);                         // 释放兄弟节点内存
    } else {      // 与左兄弟合并
        for(int i=0; i<node->keynum; i++) {    // 合并当前节点到左兄弟
            sibling->keys[sibling->keynum+i] = node->keys[i];
            sibling->books[sibling->keynum+i] = node->books[i];
        }
        sibling->keynum += node->keynum;
        sibling->next = node->next;            // 维护叶子节点链表[8](@ref)
        if(node->next) node->next->prev = sibling;
        remove_entry(parent, index);           // 移除父节点对应键
        free(node);                            // 释放当前节点内存
    }
    
    // 如果根节点空了的话
    if (parent == tree->root && parent->keynum == 0) { // 根节点空处理
        tree->root = use_right ? node : sibling;       // 更新根指针
        free(parent);
    } else if (parent->keynum < (M+1)/2) {  // 递归调整父节点
        adjust_tree(tree, parent);          // 类似 boltdb 的 rebalance 策略
    }
}

/* B+树节点删除核心逻辑 */
void delete_entry(BPlusTree* tree, BPlusNode* node, int key) {
    // 查找键值位置（线性搜索适用于小规模节点）
    int pos = 0;
    while (pos < node->keynum && key > node->keys[pos]) pos++;
    
    // 验证找到有效键值（避免越界访问）
    if (pos < node->keynum && node->keys[pos] == key) {
        remove_entry(node, pos);  // 执行数组元素移除
        adjust_tree(tree, node);  // 触发树结构调整（可能涉及借元素/节点合并）
    }
}

/* 书籍数据持久化到文件 */
void save_books() {
    // 以覆盖写模式打开数据文件（存在数据丢失风险，建议采用WAL日志）
    FILE* fp = fopen(FILENAME, "w");
    // 遍历叶子节点链表（B+树范围查询特性）[4](@ref)
    BPlusNode* leaf = library_tree.first_leaf;
    while (leaf) {
        // 遍历当前叶子节点所有有效书籍
        for (int i = 0; i < leaf->keynum; i++) {
            Book* b = leaf->books[i];
            // CSV格式写入：编号,书名,作者,总库存,当前库存（注意字段顺序一致性）[8](@ref)
            fprintf(fp, "%d,%s,%s,%d,%d\n", 
                   b->number, b->name, b->author, b->total, b->current);
        }
        leaf = leaf->next;  // 通过预置的链表指针遍历[4](@ref)
    }
    fclose(fp);  // 必须关闭文件确保数据刷盘（否则可能丢失部分写入）
}

/* 数据持久化加载 */
void load_books() {
    // 以只读模式打开数据文件（建议增加文件路径检查）
    FILE* fp = fopen(FILENAME, "r");
    if (!fp) return;  // 未处理文件打开失败场景[6](@ref)

    char line[256];   // 行缓冲（注意字段超长风险）
    // 逐行读取CSV格式数据（需考虑大文件内存优化）
    while (fgets(line, sizeof(line), fp)) {
        Book* book = malloc(sizeof(Book));  // 动态内存分配
        
        // CSV解析逻辑（存在线程安全问题，strtok不可重入）
        char* token = strtok(line, ",");    // 提取书籍编号
        book->number = atoi(token);         // 未校验转换有效性
        
        token = strtok(NULL, ",");          // 提取书名
        strncpy(book->name, token, LENGTH); // 潜在截断风险
        
        token = strtok(NULL, ",");          // 提取作者
        strncpy(book->author, token, LENGTH);
        
        token = strtok(NULL, ",");          // 提取总库存
        book->total = atoi(token);          // 建议改用strtol校验
        
        token = strtok(NULL, "\n");         // 提取当前库存
        book->current = atoi(token);
        
        book->borrowList = NULL;            // 初始化借阅链表
        // 插入B+树（触发自动平衡调整）
        bplus_insert(&library_tree, book);
    }
    fclose(fp);  // 必须关闭文件描述符（避免资源泄漏）
}

/* B+树索引查询 */
Book* search_book(int number) {
    BPlusNode* node = library_tree.root;  // 从根节点开始搜索
    // 层次遍历B+树结构（时间复杂度O(log_m N)）
    while (node) {
        int i = 0;
        // 线性搜索键值（可优化为二分查找提升性能
        while (i < node->keynum && number > node->keys[i]) i++;
        
        if (node->is_leaf) {  // 到达叶子节点层
            // 精确匹配检查（B+树叶子节点有序存储特性）
            if (i < node->keynum && node->keys[i] == number) {
                return node->books[i];  // 返回数据指针
            }
            return NULL;  // 未找到记录（未处理并发修改场景）
        }
        node = node->children[i];  // 递归进入子节点
    }
    return NULL;  // 空树处理
}

/* 图书借阅核心逻辑 */
void borrow_book(int number, int borrowerId) {
    // 通过 B+ 树索引检索书籍（时间复杂度 O(log_m N)）
    Book* book = search_book(number);
    // 验证书籍存在且可借库存充足（类似网页3的状态检查）
    if (book && book->current > 0) {
        book->current--; // 更新当前可借数量（类似网页1的库存更新逻辑）
        
        // 创建借阅记录节点（需检查 malloc 是否成功）
        BorrowRecord* record = malloc(sizeof(BorrowRecord));
        record->borrowerId = borrowerId;         // 记录借阅者ID
        record->dueDate = time(NULL) + 604800;   // 设置7天有效期（时间戳处理）
        
        /* 链表头插法更新借阅记录 */
        record->next = book->borrowList; // 新节点指向原链表头（类似网页5的状态更新）
        book->borrowList = record;       // 更新链表头指针
    }
}

/* 图书归还核心逻辑 */
void return_book(int number, int borrowerId) {
    // 通过 B+ 树索引检索书籍
    Book* book = search_book(number);
    if (!book) return; // 书籍不存在时提前返回

    /* 双指针遍历借阅链表（高效删除节点）*/
    BorrowRecord **prev = &book->borrowList; // 二级指针用于修改前驱节点的next
    while (*prev) {
        if ((*prev)->borrowerId == borrowerId) {
            // 删除匹配节点
            BorrowRecord* temp = *prev; 
            *prev = temp->next;  // 前驱节点指向当前节点的下一节点
            free(temp);          // 释放内存（需确保无野指针）
            book->current++;     // 恢复库存
            return;
        }
        prev = &(*prev)->next; // 移动指针继续遍历
    }
}

/* B+树索引删除核心逻辑 */
void delete_book(int number) {
    // 从B+树首叶子节点开始遍历（利用叶子节点链表特）
    BPlusNode* leaf = library_tree.first_leaf;
    while (leaf) {
        // 在当前叶子节点内线性搜索目标键（可优化为二分查找）
        int pos = 0;
        while (pos < leaf->keynum && number > leaf->keys[pos]) pos++;
        
        /* 找到目标书籍时的处理流程 */
        if (pos < leaf->keynum && leaf->keys[pos] == number) {
            // 释放借阅记录链表（避免内存泄漏）
            BorrowRecord* curr = leaf->books[pos]->borrowList;
            while (curr) {
                BorrowRecord* temp = curr;
                curr = curr->next;
                free(temp); // 逐节点释放内存
            }
            
            // 释放图书对象内存
            free(leaf->books[pos]);
            
            /* 执行B+树节点删除操作（可能触发树结构调整）*/
            delete_entry(&library_tree, leaf, number); // 内部包含adjust_tree调用
            return; // 删除完成后立即退出（假设书籍编号唯一）
        }
        leaf = leaf->next; // 链表指针后移（B+树叶子链特性）
    }
}

/* 全量数据展示功能 */
void display_books() {
    // 从首叶子节点开始遍历（利用B+树顺序访问优势）
    BPlusNode* current = library_tree.first_leaf;
    printf("\n=== 图书列表 ===\n");
    
    /* 双层循环遍历所有数据 */
    while (current) {
        // 遍历当前叶子节点内所有有效书籍
        for (int i = 0; i < current->keynum; i++) {
            Book* b = current->books[i];
            
            /* 格式化输出书籍基础信息 */
            printf("[%d] %-20s 作者:%-10s 库存:%d/%d", 
                  b->number, b->name, b->author, b->current, b->total);
            
            /* 借阅记录链表遍历 */
            if (b->borrowList) {
                printf(" 借阅者:");
                BorrowRecord* r = b->borrowList;
                while (r) { // 遍历链表所有节点
                    printf("%d", r->borrowerId);
                    if (r->next) printf(", "); // 添加分隔符
                    r = r->next;
                }
            }
            printf("\n"); // 换行分隔不同书籍
        }
        current = current->next; // 通过链表指针访问下一叶子节点
    }
}

/* B+树结构可视化函数 */
void display_tree(BPlusNode* node, int level) {
    if (!node) return;  // 空节点终止递归
    
    // 打印当前层级的节点信息
    printf("Level %d: ", level);  // 显示当前树层级
    for (int i = 0; i < node->keynum; i++)
        printf("%d ", node->keys[i]);  // 遍历输出当前节点所有键值
    printf("\n");
    
    // 递归遍历子节点（非叶子节点才有子节点）
    if (!node->is_leaf)  // 判断是否为非终端节点
        for (int i = 0; i <= node->keynum; i++)
            display_tree(node->children[i], level+1);  // 深度优先遍历子树
}

/* 用户交互界面 */
void show_menu() {
    printf("\n===== 图书管理系统 =====\n");  // 标题样式参考网页10的界面设计
    printf("1. 添加新书\n");      // 对应insert_entry操作
    printf("2. 删除书籍\n");      // 对应delete_entry操作
    printf("3. 借阅书籍\n");      // 类似网页1的borrow_book逻辑
    printf("4. 归还书籍\n");      // 类似网页1的return_book逻辑
    printf("5. 查看所有书籍\n");  // 对应display_books功能
    printf("6. 显示树结构\n");    // 调用display_tree函数
    printf("7. 退出系统\n");      // 退出前应调用保存函数
    printf("请输入选择: ");
}

/* 安全输入处理函数 */
int get_int_input(const char* prompt) {
    int value;
    while(1) {
        printf("%s", prompt);  // 显示输入提示语
        if(scanf("%d", &value) == 1) {  // 验证整数输入有效性
            while(getchar() != '\n');  // 清除输入缓冲区[10](@ref)
            return value;
        }
        printf("输入无效，请重新输入！\n");  // 错误提示
        while(getchar() != '\n');  // 清除错误输入[6,10](@ref)
    }
}

/* 系统主控模块 */
int main() {
    load_books();  // 启动时加载持久化数据[7,8](@ref)
    
    // 主循环实现菜单驱动界面[3,6](@ref)
    while(1) {
        show_menu();  // 显示用户菜单（参考网页3的菜单布局）
        int choice = get_int_input("");  // 安全输入验证机制[1](@ref)
        
        switch(choice) {
            case 1: {  // 新增/更新图书功能
                int number = get_int_input("请输入书号: ");
                char name[LENGTH], author[LENGTH];
                printf("请输入书名: ");
                fgets(name, LENGTH, stdin);  // 改用fgets防止缓冲区溢出[7](@ref)
                name[strcspn(name, "\n")] = 0;  // 去除换行符（比strtok更安全）
                
                printf("请输入作者: ");
                fgets(author, LENGTH, stdin);
                author[strcspn(author, "\n")] = 0;
                
                int total = get_int_input("请输入总库存量: ");
                
                // 检查图书是否存在（利用B+树索引快速检索[7,8](@ref)）
                if(search_book(number)) {
                    printf("书籍已存在，增加库存量\n");
                    Book* existing = search_book(number);
                    existing->total += total;    // 更新总库存
                    existing->current += total;  // 同步当前可借量（避免数据不一致[7](@ref)）
                } else {
                    // 动态内存分配新图书对象[1](@ref)
                    Book* new_book = malloc(sizeof(Book));
                    new_book->number = number;
                    strcpy(new_book->name, name);    // 字符串拷贝
                    strcpy(new_book->author, author);
                    new_book->total = total;
                    new_book->current = total;       // 初始化可借数量
                    new_book->borrowList = NULL;     // 初始化借阅链表
                    bplus_insert(&library_tree, new_book);  // 插入B+树（触发自动平衡[7](@ref)）
                }
                break;
            }
            case 2: {  // 删除图书功能
                int number = get_int_input("请输入要删除的书号: ");
                delete_book(number);  // 调用删除函数（含内存释放和树结构调整[7](@ref)）
                break;
            }
            case 3: {  // 借阅功能
                int number = get_int_input("请输入要借阅的书号: ");
                int borrower = get_int_input("请输入借书证号: ");
                borrow_book(number, borrower);  // 更新库存并记录借阅（参考网页1/5）
                break;
            }
            case 4: {  // 归还功能
                int number = get_int_input("请输入要归还的书号: ");
                int borrower = get_int_input("请输入借书证号: ");
                return_book(number, borrower);  // 删除借阅记录并恢复库存[1,5](@ref)
                break;
            }
            case 5:  // 展示全部数据
                display_books();  // 遍历B+树叶子节点链表[7](@ref)
                break;
            case 6:  // 调试功能
                display_tree(library_tree.root, 0);  // 递归显示B+树结构[7](@ref)
                break;
            case 7:  // 退出系统
                save_books();  // 数据持久化到文件（参考网页8的文件操作）
                printf("数据已保存，再见！\n");
                exit(0);  // 安全退出程序
            default:  // 错误处理
                printf("无效选择！\n");
        }
    }
    return 0;
}