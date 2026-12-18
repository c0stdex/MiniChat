// MiniGPT. Один блок авторегрессионного Transformer, обучение на CPU.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
namespace fs = std::filesystem;
constexpr int D=32, C=32, LIMIT=8192, BATCH=16;
constexpr int UNKNOWN=0, USER=1, BOT=2, END=3, TEXT=4;
using Vec=array<float,D>;
using History=deque<int>;
void push(History& h,int x){
    if(h.size()==C) h.pop_front();
    h.push_back(x);
}

// Простая нормализация для русского и английского текста UTF-8.
vector<string> tokenize(const string& s){
    vector<string> tokens;
    string word;
    auto flush=[&]{ if(!word.empty()) tokens.push_back(word); word.clear(); };
    for(size_t i=0;i<s.size();){
        unsigned char a=s[i++];
        if(a<=32){ flush(); continue; }
        if(a<128){
            if(string(".,!?:;()").find(char(a))!=string::npos){
                flush(); tokens.emplace_back(1,char(a));
            } else word+=char(a>='A'&&a<='Z'?a+32:a);
            continue;
        }
        int n=a<194?0:a<224?2:a<240?3:a<=244?4:0;
        if(!n || i+n-1>s.size()) throw runtime_error("Нужен файл UTF-8");
        for(int j=0;j<n-1;j++) if((s[i+j]&192)!=128) throw runtime_error("Ошибка UTF-8");
        unsigned char b=s[i];
        if(a==208 && b>=144 && b<=175){
            word+=char(b<160?208:209); word+=char(b<160?b+32:b-32);
        } else if(a==208 && b==129) word+="ё";
        else if(s.compare(i-1,n,"\xef\xbb\xbf")!=0) word.append(s,i-1,n);
        i+=n-1;
    }
    flush(); return tokens;
}

struct Vocab {
    vector<string> words={"<unk>","<user>","<bot>","<end>","<text>"};
    unordered_map<string,int> ids;
    int get(const string& w,bool add=false){
        auto it=ids.find(w);
        if(it!=ids.end()) return it->second;
        if(!add || words.size()>=LIMIT || w.size()>256) return UNKNOWN;
        int k=int(words.size()); ids[w]=k; words.push_back(w); return k;
    }
};

float dot(const Vec& x,const Vec& y){
    float s=0; for(int i=0;i<D;i++) s+=x[i]*y[i]; return s;
}
void add(Vec& x,const Vec& y,float a=1){
    for(int i=0;i<D;i++) x[i]+=a*y[i];
}
struct Matrix {
    vector<Vec> w,g,m,v;
    Matrix(int rows,mt19937& rng):w(rows),g(rows),m(rows),v(rows){
        normal_distribution<float> init(0,0.12f);
        for(auto& row:w) for(auto& x:row) x=init(rng);
    }
    Vec apply(const Vec& x)const{
        Vec y{}; for(int i=0;i<D;i++) y[i]=dot(w[i],x); return y;
    }
    Vec backward(const Vec& x,const Vec& dy){
        Vec dx{};
        for(int i=0;i<D;i++){ add(g[i],x,dy[i]); add(dx,w[i],dy[i]); }
        return dx;
    }
    void update(uint64_t step){
        float rate=0.004f*sqrt(1-pow(0.999,double(step)))/(1-pow(0.9,double(step)));
        for(size_t r=0;r<w.size();r++) for(int j=0;j<D;j++){
            float a=clamp(g[r][j]/BATCH,-1.f,1.f);
            float& u=m[r][j]; float& z=v[r][j];
            u=0.9f*u+0.1f*a; z=0.999f*z+0.001f*a*a;
            w[r][j]-=rate*u/(sqrt(z)+1e-8f);
            g[r][j]=0;
        }
    }
};
void softmax(vector<float>& p){
    float peak=*max_element(p.begin(),p.end()),sum=0;
    for(float& a:p){ a=exp(a-peak); sum+=a; }
    for(float& a:p) a/=sum;
}

struct Model {
    Vocab vocab;
    mt19937 rng{42};
    Matrix emb,pos,Q,K,V,F,G,out;
    uint64_t steps=0;
    explicit Model(const Vocab& voc):vocab(voc),emb(voc.words.size(),rng),pos(C,rng),
        Q(D,rng),K(D,rng),V(D,rng),F(D,rng),G(D,rng),out(voc.words.size(),rng){}
    array<Matrix*,8> matrices(){ return {&emb,&pos,&Q,&K,&V,&F,&G,&out}; }

    // Вычисляем только последнюю позицию. В контексте нет будущих слов.
    vector<float> run(const History& h,int target=-1,float temp=1){
        int n=int(h.size()), last=n-1;
        array<Vec,C> x,k,v;
        vector<float> a(n);
        for(int t=0;t<n;t++){
            x[t]=emb.w[h[t]]; add(x[t],pos.w[last-t]);
            k[t]=K.apply(x[t]); v[t]=V.apply(x[t]);
        }
        Vec q=Q.apply(x[last]);
        for(int t=0;t<n;t++) a[t]=dot(q,k[t])/sqrt(float(D));
        softmax(a);
        Vec context{};
        for(int t=0;t<n;t++) add(context,v[t],a[t]);
        Vec z=x[last]; add(z,context);
        Vec hidden=F.apply(z);
        for(float& u:hidden) u=tanh(u);
        Vec y=G.apply(hidden); add(y,z);
        vector<float> p(out.w.size());
        for(size_t i=0;i<p.size();i++) p[i]=dot(out.w[i],y)/temp;
        if(target<0) for(int i:{UNKNOWN,USER,BOT,TEXT}) p[i]=-1e30f;
        softmax(p);
        if(target<0) return p;

        // Градиент перекрёстной энтропии, затем MLP и self-attention.
        Vec dy{};
        for(int i=0;i<int(p.size());i++){
            float d=p[i]-(i==target);
            add(out.g[i],y,d); add(dy,out.w[i],d);
        }
        Vec dh=G.backward(hidden,dy);
        for(int i=0;i<D;i++) dh[i]*=1-hidden[i]*hidden[i];
        Vec dz=F.backward(z,dh); add(dz,dy);
        Vec dq{};
        float avg=dot(dz,context);
        for(int t=0;t<n;t++){
            float ds=a[t]*(dot(dz,v[t])-avg)/sqrt(float(D));
            add(dq,k[t],ds);
            Vec dk{},dv{}; add(dk,q,ds); add(dv,dz,a[t]);
            Vec dx=K.backward(x[t],dk); add(dx,V.backward(x[t],dv));
            add(emb.g[h[t]],dx); add(pos.g[last-t],dx);
        }
        Vec dx=Q.backward(x[last],dq); add(dx,dz);
        add(emb.g[h.back()],dx); add(pos.g[0],dx);
        return p;
    }
};

// Контрольная точка содержит словарь, веса и оба момента Adam.
void save(Model& m,const string& name){
    string tmp=name+".partial";
    ofstream f(tmp,ios::binary);
    f<<"MGPT32v1 "<<m.steps<<" "<<m.vocab.words.size()<<"\n";
    for(size_t i=5;i<m.vocab.words.size();i++) f<<m.vocab.words[i]<<"\n";
    for(auto a:m.matrices()) for(auto b:{&a->w,&a->m,&a->v})
        f.write(reinterpret_cast<const char*>(b->data()),b->size()*sizeof(Vec));
    f.close();
    if(!f) throw runtime_error("Не удалось записать модель");
    fs::rename(tmp,name);
}
Model load(const string& name){
    ifstream f(name,ios::binary);
    string tag,w; uint64_t step; int count;
    runtime_error bad("Не удалось прочитать модель MiniGPT");
    if(!(f>>tag>>step>>count)||tag!="MGPT32v1"||count<6||count>LIMIT||f.get()!='\n') throw bad;
    Vocab voc;
    for(int i=5;i<count;i++) if(!getline(f,w)||w.empty()||voc.get(w,true)!=i) throw bad;
    Model m(voc); m.steps=step;
    for(auto a:m.matrices()) for(auto b:{&a->w,&a->m,&a->v}){
        if(!f.read(reinterpret_cast<char*>(b->data()),b->size()*sizeof(Vec))) throw bad;
        for(auto& row:*b) for(float x:row)
            if(!isfinite(x)||abs(x)>1e8f||(b==&a->v && x<0)) throw bad;
    }
    return m;
}
Vocab scan(const string& path){
    ifstream f(path); string line; Vocab voc;
    if(!f) throw runtime_error("Не найден файл "+path);
    while(getline(f,line)) for(auto& w:tokenize(line)) voc.get(w,true);
    if(f.bad()||voc.words.size()==5) throw runtime_error("Проверь содержимое файла");
    if(voc.words.size()==LIMIT) cout<<"Достигнут предел словаря. Новые слова будут заменены на <unk>.\n";
    return voc;
}
void train(Model& m,const string& path,int epochs,const string& file){
    for(int e=1;e<=epochs;e++){
        ifstream f(path); string line; History h;
        double loss=0; size_t total=0,unknown=0; int batch=0;
        auto update=[&]{
            ++m.steps;
            for(auto a:m.matrices()) a->update(m.steps);
            batch=0;
        };
        auto learn=[&](int id){
            auto p=m.run(h,id);
            loss-=log(max(p[id],1e-30f)); ++total;
            push(h,id);
            if(++batch==BATCH) update();
        };
        while(getline(f,line)){
            if(line.find_first_not_of(" \r\t")==string::npos){ h.clear(); continue; }
            auto tab=line.find('\t');
            if(tab==string::npos){ h.clear(); push(h,TEXT); }
            else{
                push(h,USER);
                for(auto& w:tokenize(line.substr(0,tab))){
                    if(w=="!"||w=="?") continue;
                    int id=m.vocab.get(w); unknown+=id==UNKNOWN; push(h,id);
                }
                push(h,BOT);
            }
            for(auto& w:tokenize(tab==string::npos?line:line.substr(tab+1))){
                int id=m.vocab.get(w); unknown+=id==UNKNOWN;
                if(id==UNKNOWN) push(h,id); else learn(id);
            }
            learn(END);
        }
        if(!total||f.bad()) throw runtime_error("Не удалось прочитать данные");
        if(batch) update();
        if(e==1||e%10==0||e==epochs){
            cout<<"Эпоха "<<e<<"/"<<epochs<<" | ошибка "<<loss/total<<" | неизвестных токенов "<<unknown<<endl;
        }
        if(e%10==0||e==epochs) save(m,file);
    }
}
void chat(Model& m){
    History h; float temp=0.35f; string line;
    mt19937 gen(random_device{}());
    cout<<"Команды: /reset, /temp 0.5, /text начало фразы, /exit\n";
    while(cout<<"Ты > "<<flush,getline(cin,line)){
        if(line=="/exit") break;
        if(line=="/reset"){ h.clear(); cout<<"История очищена.\n"; continue; }
        if(line.rfind("/temp",0)==0){
            istringstream in(line.substr(5)); float t; string extra;
            if(in>>t && t>=0.05f && t<=2 && !(in>>extra)) temp=t;
            cout<<"Температура "<<temp<<" (от 0.05 до 2)\n"; continue;
        }
        bool plain=line.rfind("/text ",0)==0;
        auto words=tokenize(plain?line.substr(6):line);
        if(words.empty()) continue;
        History ctx=plain?History{}:h;
        push(ctx,plain?TEXT:USER);
        int known=0;
        for(auto& w:words){
            if(!plain && (w=="!"||w=="?")) continue;
            int id=m.vocab.get(w); known+=id!=UNKNOWN; push(ctx,id);
        }
        if(!known){ cout<<"Не знаю этих слов. Попробуй другую фразу.\n"; continue; }
        if(!plain) push(ctx,BOT);
        cout<<"MiniGPT > ";
        if(plain) cout<<line.substr(6);
        for(int i=0;i<48;i++){
            auto p=m.run(ctx,-1,temp);
            int id=discrete_distribution<int>(p.begin(),p.end())(gen);
            if(id==END) break;
            auto& w=m.vocab.words[id];
            if((i||plain)&&string(".,!?:;)").find(w)==string::npos) cout<<" ";
            cout<<w; push(ctx,id);
        }
        cout<<"\n";
        if(!plain){ push(ctx,END); h=ctx; }
    }
}
int main(int argc,char** argv) try {
    if(argc==1){
        string path="demo.txt",file="demo.mgpt";
        if(!fs::exists(path)){
            auto dir=fs::absolute(argv[0]).parent_path();
            if(!fs::exists(dir/path)) dir=dir.parent_path();
            path=(dir/path).string(); file=(dir/file).string();
        }
        if(!fs::exists(file)){
            if(fs::exists(file+".partial")) throw runtime_error("Проверь временный файл "+file+".partial");
            Model demo(scan(path)); train(demo,path,100,file);
        }
        auto m=load(file); chat(m);
    } else if(argc==3 && string(argv[1])=="chat"){
        auto m=load(argv[2]); chat(m);
    } else if(argc==5 && (string(argv[1])=="train"||string(argv[1])=="resume")){
        bool resume=string(argv[1])=="resume";
        string path=argv[2],file=argv[3];
        if(!resume && fs::exists(file)) throw runtime_error("Файл существует. Выбери другое имя или resume");
        if(fs::exists(file+".partial")) throw runtime_error("Проверь временный файл "+file+".partial");
        int epochs=stoi(argv[4]);
        if(epochs<1||epochs>100000) throw runtime_error("Укажи от 1 до 100000 эпох");
        Model m=resume?load(file):Model(scan(path));
        train(m,path,epochs,file);
    } else {
        cerr<<"MiniGPT train|resume data.txt model.mgpt epochs\nMiniGPT chat model.mgpt\n"; return 1;
    }
} catch(const exception& e){ cerr<<"Ошибка: "<<e.what()<<"\n"; return 1; }
