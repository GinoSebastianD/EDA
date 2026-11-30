#include "iostream"
#include "vector"
#include "climits"
#include "algorithm"


using namespace std;

struct Punto
{
	float x;
	float y;
};

struct resultadoKmeans
{
	vector<Punto> centroides;
	vector<int> etiquetas;
	int iteraciones;

	float inercia;

};

float numaleatorio() {
	return (float)(rand()) / (float)(rand());
}



vector<Punto> generarpuntos(int N) {

	vector<Punto> pts(N);
	for (int i = 0; i < N; i++)
	{
		pts[i].x = numaleatorio();
		pts[i].y = numaleatorio();
	}
	return pts;
}

float distancia(Punto& a, Punto& b) {
	float dx = a.x - b.x;
	float dy = a.y - b.y;

	return sqrt(dx*dx + dy * dy);

}

int centroidemascercano(Punto& p,vector<Punto>& centroides) {
	
	int mejor = 0;
	float dmin = numeric_limits<float>::max();
	for (size_t i = 0; i < centroides.size(); i++)
	{
		float d = distancia(p, centroides[i]);
		if (d < dmin)
		{
			dmin = d;
			mejor = (int)i;
		}
	}
	return mejor;

}

resultadoKmeans kmins(vector<Punto>& pts, int k, int maxiteraciones = 100) {
	int n = (int)pts.size();
	resultadoKmeans res;
	res.etiquetas.assign(n, -1);
	res.inercia = 0;
	res.iteraciones = 0;

	if (k <= 0  || k == 0)
	{
		return res;
	}
	if (k > n)
	{
		k = n;
	}

	vector<bool> usados(n, false);
	while ((int)res.centroides.size() < k)
	{
		int idx = rand() % n;
		if (!usados[idx])
		{
			usados[idx] = true;
			res.centroides.push_back(pts[idx]);
		}

	}

	bool cambio = true;
	while (cambio && res.iteraciones < maxiteraciones)
	{
		cambio = false;
		res.iteraciones++;

		for (int i = 0; i < n ; i++)
		{
			int c = centroidemascercano(pts[i], res.centroides);
			if (c != res.etiquetas[i])
			{
				res.etiquetas[i] = c;
				cambio = true;
			}

		}

		vector<Punto> sumas(k, { 0,0 });
		vector<int> conteo(k, 0);
		for (int i = 0; i < n ; i++)
		{
			sumas[res.etiquetas[i]].x = sumas[res.etiquetas[i]].x + pts[i].x;
			sumas[res.etiquetas[i]].y = sumas[res.etiquetas[i]].y + pts[i].y;
			conteo[res.etiquetas[i]]++;
		}

		for (int j = 0; j < k; j++)
		{
			if (conteo[j] > 0)
			{
				res.centroides[j].x = sumas[j].x / conteo[j];
				res.centroides[j].y = sumas[j].y / conteo[j];
			}
			else
			{
				res.centroides[j] = pts[rand() % n];
				cambio = true;
			}

		}
	}

	for (int i = 0 ; i < n; i++)
	{
		float inercia = distancia(pts[i], res.centroides[res.etiquetas[i]]);
		res.inercia = res.inercia + inercia * inercia;
	
	}

	return res;

}


int algoritmoCodos(vector<Punto>& pts,int kmax , int reinicios = 10) {
	
	vector<float> inercia(kmax + 1, 0);
	for (int i = 1; i <= kmax; i++)
	{
		float mejor = numeric_limits<float>::max();
		for ( int k = 0 ; k < reinicios; k++) 
		{
			float in = kmins(pts, i).inercia;
			if (in < mejor)
			{
				mejor = in;
			}
		}
		inercia[i] = mejor;
	
	}

	float i1 = inercia[1];
	float iN = inercia[kmax];

	int mejor = 1;
	float maxdist = -1;

	for (int i = 1 ; i <= kmax ; i++)
	{
		float x = (float)(i - 1) / (float)(kmax-1);
		float y = (inercia[i] - iN) / (i1 - iN);
		float d = fabs(x + y - 1.0f);

		if (d > maxdist)
		{
			maxdist = d;
			mejor = i;
		}
	}

	return mejor;

}

void imprimirkmins(vector<Punto>& pts, resultadoKmeans& r) {

	for (size_t i = 0; i < pts.size(); i++) {
		cout << "Punto " << i << " (" << pts[i].x << ", " << pts[i].y << ")"
			<< " -> cluster " << r.etiquetas[i] << "\n";
	}

}


////////DBSCAMMMM

const int SIN_VISITAR = -2;
const int RUIDO = -2;

struct soldbscam
{
	vector<int> etiquetas;
	int numcluster;
	int numruido;
};

struct parametro
{
	float eps;
	int minpuntos;
};

vector<int> queryvecinos(vector<Punto>& pts, int idx, float eps) {
	vector<int> vecinos;
	for (size_t i = 0; i < pts.size(); i++)
	{
		if (distancia(pts[i],pts[idx]) <= eps )
		{
			vecinos.push_back((int)i);
		}
	}

	return vecinos;

}



soldbscam dbscam(vector<Punto>& pts, int minpuntos, float eps) {
	int n = (int)pts.size();
	soldbscam sol;
	sol.etiquetas.assign(n, SIN_VISITAR);
	sol.numcluster = 0;
	sol.numruido = 0;

	for (int i = 0; i < n; i++)
	{
		if (sol.etiquetas[i] != SIN_VISITAR)
		{
			continue;
		}

		vector<int> vecinos = queryvecinos(pts, i, eps);

		if ((int)vecinos.size() < minpuntos)
		{
			sol.etiquetas[i] = RUIDO;
			continue;
		}

		int cluster = sol.numcluster;
		sol.numcluster++;
		sol.etiquetas[i] = cluster;

		for (size_t s = 0; s < vecinos.size(); s++)
		{
			int j = vecinos[s];
			if (sol.etiquetas[j] == RUIDO)
			{
				sol.etiquetas[j] = cluster;
			}
			if (sol.etiquetas[j] != SIN_VISITAR)
			{
				continue;
			}
			
			sol.etiquetas[j] = cluster;

			vector<int> vecinosj = queryvecinos(pts, j, eps);
			if (vecinosj.size() >= minpuntos)
			{
				for (size_t t = 0; t < vecinosj.size() ; t++)
				{
					vecinos.push_back(vecinosj[t]);
				}
			}
		}
	}

	for (int i = 0 ; i< n; i++)
	{
		if (sol.etiquetas[i] == RUIDO)
		{
			sol.numruido++;
		}
	}

	return sol;

}

parametro preprocesamientodbscam(vector<Punto>& pts) {
	parametro params;
	params.minpuntos = 4;
	params.eps = 1.0f;

	int n = (int)pts.size();
	int k = params.minpuntos - 1;

	if (n <= params.minpuntos)
	{
		return params;
	}

	//paso 1 kdistancias de cada punto
	vector<float> kdist(n);
	for (int i = 0 ; i < n; i++)
	{
		vector<float> dist;
		for (int j = 0; j < n; j++)
		{
			if (i != j)
			{
				dist.push_back(distancia(pts[i], pts[j]));
			}
		}
		sort(dist.begin(), dist.end());
		kdist[i] = dist[k - 1];
	}

	//paso2 ordenar la curba de menor a mayor

	sort(kdist.begin(), kdist.end());

	//paso3 y 4 : buscar el codo
	float ymin = kdist[0];
	float ymax = kdist[n - 1];

	if (ymax - ymin <= 0)
	{
		params.eps = ymax > 0 ? ymax : 1.0f;
		return params;
	}

	int mejor = 0;
	float maxdist = -1.0f;

	for (int i = 0 ; i < n; i++)
	{
		float x = (float)i / (float)(n - 1);
		float y = (kdist[i] - ymin) / float(ymax - ymin);
		float dis = fabs(x - y);
		if (dis > maxdist)
		{
			maxdist = dis;
			mejor = i;
		}
	}

	params.eps = kdist[mejor];
	if (params.eps <=0)
	{
		params.eps = 1e-3f;
		
	}
	return params;



}


void imprimirdbscan(const vector<Punto>& pts, const soldbscam& r) {

	for (size_t i = 0; i < pts.size(); i++) {
		cout << "Punto " << i << " (" << pts[i].x << ", " << pts[i].y << ")";
		if (r.etiquetas[i] == RUIDO)
		{
			cout << " -> ruido\n";
		}
		else
		{
			cout << " -> cluster " << r.etiquetas[i] << "\n";
		}
	}
	cout << "\nClusters encontrados: " << r.numcluster << "\n";
	cout << "Puntos de ruido: " << r.numruido << "\n";
}

int main() {
	srand((unsigned)time(nullptr));
	int Kmax = 8;
	
	vector<Punto> puntos = generarpuntos(60);

	int k = algoritmoCodos(puntos,Kmax);
	cout << "k: " << k << endl;
	resultadoKmeans res = kmins(puntos,k);
	imprimirkmins(puntos, res);
	

	cout << "\n===== DBSCAN =====\n";
	parametro params = preprocesamientodbscam(puntos);
	cout << "Parametros elegidos -> eps: " << params.eps
		<< ", minPts: " << params.minpuntos << "\n\n";

	soldbscam resD = dbscam(puntos, params.minpuntos , params.eps);
	imprimirdbscan(puntos, resD);

}
