#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <set>
#include <cmath>
using namespace std;
#define int long long
#define dl double
#define pb push_back
#define fi first
#define se second
#define all(x) (x).begin(), (x).end()
#define vmin(a) *min_element(all(a))
#define vmax(a) *max_element(all(a))
#define sz(x) (int)(x).size()
#define lb lower_bound
#define ub upper_bound
#define gi greater<int>
#define py cout << "YES" << '\n'
#define pn cout << "NO" << '\n'
#define forn(i, e) for (int i = 0; i < e; i++)
#define forsn(i, s, e) for (int i = s; i < e; i++)
#define rforn(i, s) for (int i = s; i >= 0; i--)
#define rforsn(i, s, e) for (int i = s; i >= e; i--)
const char nl = '\n';

typedef vector<int> v64;
typedef vector<int> v32;
typedef pair<int, int> pll;

void solution();

int gcd(int a, int b)
{
    if (b == 0)
        return a;
    return gcd(b, a % b);
}

int lcm(int a, int b) { return (a * b) / gcd(a, b); }

void prefixsum(v64 &v)
{
    for (int i = 1; i < (int)v.size(); i++)
        v[i] += v[i - 1];
}

void postfixsum(v64 &v)
{
    for (int i = (int)v.size() - 2; i >= 0; i--)
        v[i] += v[i + 1];
}

signed main()
{
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    int t = 1;
    cin >> t;
    while (t--)
    {
        solution();
        cout << '\n';
    }
    return 0;
}

const int dx[4] = {-1, 1, 0, 0};
const int dy[4] = {0, 0, -1, 1};
int XX[] = {-1, -1, -1, 0, 0, 1, 1, 1};
int YY[] = {-1, 0, 1, -1, 1, -1, 0, 1};

int dtod(int x, int y, int colu) { return (x * colu) + y; }

void solution()
{
    string s = "";
    int n = 0;
    cin >> n;
    cin >> s;
    // cout<< s << nl;
    int ans = 0;
    map<char, int> mp;
    s += 'A';
    for (int i = 0; i < s.size(); ++i)
    {
        if (i == 0)
        {
            mp[s[i]]++;
        //     for(auto x : mp) cout << x.first << x.second << endl;
        // cout<<" ----- \n";
            continue;
        }
        if (s[i] != s[i - 1])
        {
            // cout<<"dd"<< mp.size();
            if (mp.size()== 1 && mp.begin()->second >= 2)
            {    
             ans++;
            //  cout<<ans<<endl;
            }
            mp.clear();
        }
        mp[s[i]]++;
        // for(auto x : mp) cout << x.first << x.second << endl;
        // cout<<" ----- \n";
    }
    cout << ans;
}