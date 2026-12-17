
// https://leetcode.com/problems/lfu-cache/description/?envType=problem-list-v2&envId=linked-list

class LFUCache {
public:
    class Node {
    public:
        Node* pre;
        Node* next;
        int key;
        int val;
        int fq;
        Node(int key_, int val_) {
            key = key_;
            val = val_;
            fq = 1;
        }
    };
    class DL {
    public:
        Node* head;
        Node* tail;
        int size;
        DL() {
            head = new Node(-1, -1);
            tail = new Node(-1, -1);
            head->next = tail;
            tail->pre = head;
            size = 0;
        }
        void addFront(Node* node) {
            node->pre = head;
            node->next = head->next;
            head->next->pre = node;
            head->next = node;
            size++;
        }
        void removeNode(Node* node) {
            if (size == 0)
                return;
            Node* np = node->pre;
            Node* nn = node->next;
            np->next = nn;
            nn->pre = np;
            node->pre = node->next = NULL;
            size--;
        }
        Node* removeLRU() {
            Node* node = tail->pre;
            removeNode(node);
            return node;
        }
    };
    int cap;
    int minfq;
    map<int, Node*> mp_node;
    map<int, DL*> lrumap;
    LFUCache(int capacity) {
        cap = capacity;
        minfq = 0;
    }
    void updatefq(Node* node) {
        // cout<<node->key<<" updatefq "<<minfq<<endl;
        DL* dl = lrumap[node->fq];
        //   cout<<node->key<<" updatefq "<<minfq<<endl;
        dl->removeNode(node);
        //   cout<<node->key<<" updatefq "<<minfq<<endl;
        if (minfq == node->fq && dl->size == 0) {
            minfq++;
        }
        //  cout<<node->key<<" updatefq "<<minfq<<endl;
        // cout<<" node->fq "<<node->fq<<endl;
        node->fq++;
        // cout<<" node->fq "<<node->fq<<endl;
        if (!lrumap[node->fq]) {
            lrumap[node->fq] = new DL();
        }
        lrumap[node->fq]->addFront(node);
    }
    int get(int key) {
        //   cout<<key<<" get "<<minfq<<endl;
        if (mp_node.find(key) != mp_node.end()) {
            Node* node = mp_node[key];
            updatefq(node);
            //  cout<<key<<" get "<<minfq<<endl;
            return node->val;
        }
        // cout<<key<<" get "<<minfq<<endl;
        return -1;
    }

    void put(int key, int value) {
        // cout<<key<<" put "<<minfq<<endl;

        // check if it is exist
        if (mp_node.find(key) != mp_node.end()) {
            Node* node = mp_node[key];
            //  cout<<node->key<<" "<<"  exist "<<node->fq<<" "<<minfq<<endl;
            updatefq(node);
            node->val = value;
            //  cout<<node->key<<" "<<" exist "<<node->fq<<" "<<minfq<<endl;
            return;
        }
        // check if map is full
        if (mp_node.size() == cap) {
            // cout<<key<<"full "<<minfq<<endl;
            DL* dl = lrumap[minfq];
            // if (dl) {
            Node* node = dl->removeLRU();
            mp_node.erase(node->key);
            // cout<<node->key<<" "<<"full "<<node->fq<<" "<<minfq<<endl;
            delete node;
            // }{
            // cout<<"we dont have DL" <<endl;
            // }
        }
        // put the key
        Node* node = new Node(key, value);

        if (!lrumap[1]) {
            lrumap[1] = new DL();
        }
        lrumap[1]->addFront(node);
        mp_node[key] = node;
        minfq = 1;
        // cout<<key<<" put "<<minfq<<endl;
    }
};

/**
 * Your LFUCache object will be instantiated and called as such:
 * LFUCache* obj = new LFUCache(capacity);
 * int param_1 = obj->get(key);
 * obj->put(key,value);
 */