
/*	Eddie Rangel									*/
/*	COMS B25 Intro to Programming C					*/
/* 	CH5-F.C											*/
/*	10-17-02										*/
/*	Returns Sum and Products of Doubles				*/
/*  Modified for Linux	11-14-2026    				*/


#include<stdio.h>
#include<stdarg.h>
#include<stdlib.h>

/**
 * Add a count of double-precision values passed in a variable argument list.
 *
 * @param nmbr Number of values following nmbr.
 * @return Sum of the supplied values.
 */
double sum_doubles(int nmbr, ...);

/**
 * Multiply a count of double-precision values passed in a variable argument list.
 *
 * @param nmbr Number of values following nmbr.
 * @return Product of the supplied values.
 */
double mult_doubles(int nmbr, ...);

/**
 * Read eight values, print their sum and product, then repeat with four values.
 *
 * @return 0 after successful completion.
 */
int main()
{
	double n1, n2,
		   n3, n4,
		   n5, n6,
		   n7, n8;

	system("clear");
	printf("Please enter 8 numbers: ");
	scanf("%lf%lf%lf%lf%lf%lf%lf%lf",
				&n1,&n2,&n3,&n4,&n5,&n6,&n7,&n8);

	printf("The sum of your numbers is: %.1lf\n",
				sum_doubles(8,n1,n2,n3,n4,n5,n6,n7,n8));
	printf("The product of your numbers is: %.1lf\n",
				mult_doubles(8,n1,n2,n3,n4,n5,n6,n7,n8));

   	printf("Please enter 4 numbers: ");
	scanf("%lf%lf%lf%lf",&n1,&n2,&n3,&n4);

	printf("The sum of your numbers is: %.1lf\n",
				sum_doubles(4,n1,n2,n3,n4));
    printf("The product of your numbers is: %.1lf\n",
    			mult_doubles(4,n1,n2,n3,n4));

	return 0;
}

/**
 * Read nmbr double values from a variable argument list and add them.
 */
double sum_doubles(int nmbr,...)
{
	va_list argptr;
	int i;
	double sum = 0.0;
	va_start(argptr,nmbr);
	for(i=1; i<=nmbr; ++i)
		sum += va_arg(argptr,double);
	va_end(argptr);
	return sum;
}

/**
 * Read nmbr double values from a variable argument list and multiply them.
 */
double mult_doubles(int nmbr,...)
{
	va_list argptr;
	int i;
	double product = 1;
	va_start(argptr,nmbr);
	for(i=1; i<=nmbr; ++i)
		product *= va_arg(argptr,double);
	va_end(argptr);
	return product;
}